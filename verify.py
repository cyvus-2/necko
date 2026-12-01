#!/usr/bin/env python3
"""End-to-end verification suite for standalone Mozilla Necko + PSM (Firefox 160.0.1).
Runs a local Go TLS/HTTP2/HTTP1/DoH test server (with raw ClientHello inspector)
and a C++ driver linked against libnecko.a + necko-get.
Works on both Linux and Windows MinGW-w64.
"""
import argparse
import json
import os
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile

NECKO = Path(__file__).resolve().parent
ROOT = NECKO.parent
CACHE = ROOT / "cache"

GO_SERVER_SRC = r'''package main

import (
	"bufio"
	"bytes"
	"crypto/ecdsa"
	"crypto/elliptic"
	"crypto/rand"
	"crypto/tls"
	"crypto/x509"
	"crypto/x509/pkix"
	"encoding/asn1"
	"encoding/binary"
	"encoding/json"
	"encoding/pem"
	"fmt"
	"io"
	"math/big"
	"net"
	"net/http"
	"os"
	"path/filepath"
	"strings"
	"sync"
	"sync/atomic"
	"time"
)

type HelloReport struct {
	Ciphers       []uint16 `json:"ciphers"`
	Extensions    []uint16 `json:"extensions"`
	Groups        []uint16 `json:"groups"`
	KeyShares     []uint16 `json:"key_shares"`
	SigAlgs       []uint16 `json:"sig_algs"`
	CertComp      []uint16 `json:"cert_comp"`
	Alpn          []string `json:"alpn"`
	SupportedVers []uint16 `json:"supported_vers"`
	HasGreaseEch  bool     `json:"has_grease_ech"`
	HasOCSP       bool     `json:"has_ocsp"`
	HasSCT        bool     `json:"has_sct"`
}

func parseClientHello(rec []byte) (*HelloReport, error) {
	if len(rec) < 5 || rec[0] != 0x16 {
		return nil, fmt.Errorf("not TLS handshake record")
	}
	rlen := int(binary.BigEndian.Uint16(rec[3:5]))
	if len(rec) < 5+rlen || rlen < 42 {
		return nil, fmt.Errorf("truncated handshake record")
	}
	hs := rec[5 : 5+rlen]
	if hs[0] != 0x01 {
		return nil, fmt.Errorf("not ClientHello")
	}
	hlen := int(hs[1])<<16 | int(hs[2])<<8 | int(hs[3])
	if len(hs) < 4+hlen {
		return nil, fmt.Errorf("truncated ClientHello")
	}
	p := hs[4 : 4+hlen]
	if len(p) < 34 {
		return nil, fmt.Errorf("short hello")
	}
	off := 34 // version(2) + random(32)
	if off >= len(p) {
		return nil, fmt.Errorf("short sid")
	}
	sidLen := int(p[off])
	off += 1 + sidLen
	if off+2 > len(p) {
		return nil, fmt.Errorf("short ciphers")
	}
	csLen := int(binary.BigEndian.Uint16(p[off : off+2]))
	off += 2
	if off+csLen > len(p) {
		return nil, fmt.Errorf("truncated ciphers")
	}
	rep := &HelloReport{}
	for i := 0; i+1 < csLen; i += 2 {
		rep.Ciphers = append(rep.Ciphers, binary.BigEndian.Uint16(p[off+i:off+i+2]))
	}
	off += csLen
	if off >= len(p) {
		return nil, fmt.Errorf("short comp")
	}
	compLen := int(p[off])
	off += 1 + compLen
	if off+2 > len(p) {
		return rep, nil
	}
	extTotal := int(binary.BigEndian.Uint16(p[off : off+2]))
	off += 2
	end := off + extTotal
	if end > len(p) {
		end = len(p)
	}
	for off+4 <= end {
		etype := binary.BigEndian.Uint16(p[off : off+2])
		elen := int(binary.BigEndian.Uint16(p[off+2 : off+4]))
		off += 4
		if off+elen > end {
			break
		}
		edata := p[off : off+elen]
		off += elen
		rep.Extensions = append(rep.Extensions, etype)
		switch etype {
		case 0x0005:
			rep.HasOCSP = true
		case 0x0012:
			rep.HasSCT = true
		case 0xfe0d:
			rep.HasGreaseEch = true
		case 0x000a: // supported_groups
			if len(edata) >= 2 {
				gl := int(binary.BigEndian.Uint16(edata[0:2]))
				for i := 2; i+1 < len(edata) && i < 2+gl; i += 2 {
					rep.Groups = append(rep.Groups, binary.BigEndian.Uint16(edata[i:i+2]))
				}
			}
		case 0x0033: // key_share
			if len(edata) >= 2 {
				kl := int(binary.BigEndian.Uint16(edata[0:2]))
				i := 2
				for i+4 <= len(edata) && i < 2+kl {
					grp := binary.BigEndian.Uint16(edata[i : i+2])
					klen := int(binary.BigEndian.Uint16(edata[i+2 : i+4]))
					rep.KeyShares = append(rep.KeyShares, grp)
					i += 4 + klen
				}
			}
		case 0x000d: // signature_algorithms
			if len(edata) >= 2 {
				sl := int(binary.BigEndian.Uint16(edata[0:2]))
				for i := 2; i+1 < len(edata) && i < 2+sl; i += 2 {
					rep.SigAlgs = append(rep.SigAlgs, binary.BigEndian.Uint16(edata[i:i+2]))
				}
			}
		case 0x001b: // compress_certificate
			if len(edata) >= 1 {
				cl := int(edata[0])
				for i := 1; i+1 < len(edata) && i < 1+cl; i += 2 {
					rep.CertComp = append(rep.CertComp, binary.BigEndian.Uint16(edata[i:i+2]))
				}
			}
		case 0x0010: // ALPN
			if len(edata) >= 2 {
				al := int(binary.BigEndian.Uint16(edata[0:2]))
				i := 2
				for i < len(edata) && i < 2+al {
					pl := int(edata[i])
					i++
					if i+pl <= len(edata) {
						rep.Alpn = append(rep.Alpn, string(edata[i:i+pl]))
					}
					i += pl
				}
			}
		case 0x002b: // supported_versions
			if len(edata) >= 1 {
				vl := int(edata[0])
				for i := 1; i+1 < len(edata) && i < 1+vl; i += 2 {
					rep.SupportedVers = append(rep.SupportedVers, binary.BigEndian.Uint16(edata[i:i+2]))
				}
			}
		}
	}
	return rep, nil
}

type peekConn struct {
	net.Conn
	buf []byte
}

func (c *peekConn) Read(b []byte) (int, error) {
	if len(c.buf) > 0 {
		n := copy(b, c.buf)
		c.buf = c.buf[n:]
		return n, nil
	}
	return c.Conn.Read(b)
}

type helloCaptureListener struct {
	net.Listener
	mu     sync.Mutex
	report *HelloReport
}

func (l *helloCaptureListener) Accept() (net.Conn, error) {
	c, err := l.Listener.Accept()
	if err != nil {
		return nil, err
	}
	hdr := make([]byte, 5)
	if _, err := io.ReadFull(c, hdr); err != nil {
		return &peekConn{Conn: c, buf: hdr}, nil
	}
	rlen := int(binary.BigEndian.Uint16(hdr[3:5]))
	body := make([]byte, rlen)
	if _, err := io.ReadFull(c, body); err != nil {
		return &peekConn{Conn: c, buf: append(hdr, body...)}, nil
	}
	full := append(hdr, body...)
	if rep, err := parseClientHello(full); err == nil {
		l.mu.Lock()
		if l.report == nil {
			l.report = rep
		}
		l.mu.Unlock()
	}
	return &peekConn{Conn: c, buf: full}, nil
}

func genCA(cn string) (*x509.Certificate, *ecdsa.PrivateKey, []byte) {
	key, _ := ecdsa.GenerateKey(elliptic.P256(), rand.Reader)
	tmpl := &x509.Certificate{
		SerialNumber:          big.NewInt(1),
		Subject:               pkix.Name{CommonName: cn},
		NotBefore:             time.Now().Add(-time.Hour),
		NotAfter:              time.Now().Add(24 * time.Hour),
		KeyUsage:              x509.KeyUsageCertSign | x509.KeyUsageCRLSign,
		BasicConstraintsValid: true,
		IsCA:                  true,
	}
	der, err := x509.CreateCertificate(rand.Reader, tmpl, tmpl, &key.PublicKey, key)
	if err != nil {
		panic(err)
	}
	cert, _ := x509.ParseCertificate(der)
	return cert, key, der
}

func genLeaf(ca *x509.Certificate, caKey *ecdsa.PrivateKey, dnsNames []string, mustStaple bool) tls.Certificate {
	key, _ := ecdsa.GenerateKey(elliptic.P256(), rand.Reader)
	sn, _ := rand.Int(rand.Reader, big.NewInt(1<<60))
	tmpl := &x509.Certificate{
		SerialNumber: sn,
		Subject:      pkix.Name{CommonName: dnsNames[0]},
		NotBefore:    time.Now().Add(-time.Hour),
		NotAfter:     time.Now().Add(24 * time.Hour),
		KeyUsage:     x509.KeyUsageDigitalSignature,
		ExtKeyUsage:  []x509.ExtKeyUsage{x509.ExtKeyUsageServerAuth},
		DNSNames:     dnsNames,
	}
	if mustStaple {
		val, _ := asn1.Marshal([]int{5}) // status_request = 5
		tmpl.ExtraExtensions = []pkix.Extension{{
			Id:    asn1.ObjectIdentifier{1, 3, 6, 1, 5, 5, 7, 1, 24},
			Value: val,
		}}
	}
	der, err := x509.CreateCertificate(rand.Reader, tmpl, ca, &key.PublicKey, caKey)
	if err != nil {
		panic(err)
	}
	return tls.Certificate{
		Certificate: [][]byte{der, ca.Raw},
		PrivateKey:  key,
	}
}

// Build a valid RFC 1035 DNS wire response for A, AAAA, or HTTPS (type 65 with ECHConfig + ALPN).
func buildDnsResponse(query []byte) []byte {
	if len(query) < 12 {
		return nil
	}
	// Find end of QNAME
	off := 12
	var labels []string
	for off < len(query) && query[off] != 0 {
		l := int(query[off])
		off++
		if off+l > len(query) {
			return nil
		}
		labels = append(labels, strings.ToLower(string(query[off:off+l])))
		off += l
	}
	off++ // zero byte
	if off+4 > len(query) {
		return nil
	}
	qtype := binary.BigEndian.Uint16(query[off : off+2])
	qend := off + 4
	qname := strings.Join(labels, ".")

	var out bytes.Buffer
	// Header: ID, QR=1 RD=1 RA=1, QDCOUNT=1, ANCOUNT=?
	out.Write(query[0:2])
	out.Write([]byte{0x81, 0x80})
	out.Write([]byte{0x00, 0x01})

	var ans bytes.Buffer
	ancount := uint16(0)

	if qtype == 1 && (qname == "doh-target.test" || qname == "localhost") {
		// Pointer to QNAME (0xc00c), TYPE=A(1), CLASS=IN(1), TTL=60, RDLEN=4, 127.0.0.1
		ans.Write([]byte{0xc0, 0x0c, 0x00, 0x01, 0x00, 0x01, 0x00, 0x00, 0x00, 0x3c, 0x00, 0x04, 127, 0, 0, 1})
		ancount = 1
	} else if qtype == 28 && qname == "doh-target.test" {
		// No AAAA record (NODATA), keep clean IPv4 127.0.0.1
		ancount = 0
	} else if qtype == 65 && strings.HasSuffix(qname, "doh-target.test") {
		// RFC 9460 HTTPS RR: SvcPriority=1, TargetName=".", SvcParams:
		// alpn(key=1)="h2", ech(key=5)=0x00,0x04,'E','C','H','!'
		var rdata bytes.Buffer
		rdata.Write([]byte{0x00, 0x01}) // priority = 1
		rdata.WriteByte(0x00)           // target = "."
		// key=1 (alpn), len=3, [2,'h','2']
		rdata.Write([]byte{0x00, 0x01, 0x00, 0x03, 0x02, 'h', '2'})
		// key=5 (ech), len=6, sample ECHConfigList payload
		echPayload := []byte{0x00, 0x04, 0xfe, 0x0d, 0xaa, 0xbb}
		rdata.Write([]byte{0x00, 0x05, 0x00, byte(len(echPayload))})
		rdata.Write(echPayload)

		ans.Write([]byte{0xc0, 0x0c, 0x00, 0x41, 0x00, 0x01, 0x00, 0x00, 0x00, 0x3c})
		var rlen [2]byte
		binary.BigEndian.PutUint16(rlen[:], uint16(rdata.Len()))
		ans.Write(rlen[:])
		ans.Write(rdata.Bytes())
		ancount = 1
	}

	var ac [2]byte
	binary.BigEndian.PutUint16(ac[:], ancount)
	out.Write(ac[:])
	out.Write([]byte{0x00, 0x00, 0x00, 0x00}) // NSCOUNT, ARCOUNT
	out.Write(query[12:qend])
	out.Write(ans.Bytes())
	return out.Bytes()
}

func startH2Server(cert tls.Certificate, capture *helloCaptureListener, dohHits *atomic.Int64, cacheHits *atomic.Int64, revalHits *atomic.Int64) (int, *http.Server) {
	mux := http.NewServeMux()
	var noStoreHits atomic.Int64
	mux.HandleFunc("/hello", func(w http.ResponseWriter, r *http.Request) {
		w.Header().Set("Content-Type", "text/plain")
		w.Write([]byte("hello-from-official-h2"))
	})
	mux.HandleFunc("/echo", func(w http.ResponseWriter, r *http.Request) {
		body, _ := io.ReadAll(r.Body)
		w.Header().Set("X-Method", r.Method)
		w.Write(body)
	})
	mux.HandleFunc("/large", func(w http.ResponseWriter, r *http.Request) {
		// 13 MiB deterministic binary stream
		chunk := bytes.Repeat([]byte{0x5A, 0xA5, 0x3C, 0xC3}, 16384) // 64 KiB
		for i := 0; i < 208; i++ {                                    // 208 * 64 KiB = 13 MiB
			w.Write(chunk)
		}
	})
	mux.HandleFunc("/bigheaders", func(w http.ResponseWriter, r *http.Request) {
		// > 20 KiB of headers to trigger HTTP/2 CONTINUATION frames
		val := strings.Repeat("v", 1024)
		for i := 0; i < 24; i++ {
			w.Header().Set(fmt.Sprintf("X-Cont-%02d", i), val)
		}
		w.Write([]byte("continuation-ok"))
	})
	mux.HandleFunc("/cached", func(w http.ResponseWriter, r *http.Request) {
		n := cacheHits.Add(1)
		w.Header().Set("Cache-Control", "max-age=60")
		w.Write([]byte(fmt.Sprintf("cached-%d", n)))
	})
	mux.HandleFunc("/reval", func(w http.ResponseWriter, r *http.Request) {
		n := revalHits.Add(1)
		w.Header().Set("Cache-Control", "no-cache")
		w.Header().Set("ETag", `"v1"`)
		if r.Header.Get("If-None-Match") == `"v1"` {
			w.Header().Set("X-Reval-Count", fmt.Sprintf("%d", n))
			w.WriteHeader(http.StatusNotModified)
			return
		}
		w.Write([]byte("reval-body"))
	})
	mux.HandleFunc("/nostore", func(w http.ResponseWriter, r *http.Request) {
		w.Header().Set("Cache-Control", "no-store")
		w.Write([]byte(fmt.Sprintf("nostore-%d", noStoreHits.Add(1))))
	})
	mux.HandleFunc("/vary", func(w http.ResponseWriter, r *http.Request) {
		w.Header().Set("Cache-Control", "max-age=60")
		w.Header().Set("Vary", "X-Variant")
		w.Write([]byte("variant=" + r.Header.Get("X-Variant")))
	})
	mux.HandleFunc("/redir1", func(w http.ResponseWriter, r *http.Request) {
		w.Header().Set("Location", "/redir2")
		w.WriteHeader(http.StatusFound)
	})
	mux.HandleFunc("/redir2", func(w http.ResponseWriter, r *http.Request) {
		w.Header().Set("Location", "/page")
		w.WriteHeader(http.StatusMovedPermanently)
	})
	mux.HandleFunc("/loop1", func(w http.ResponseWriter, r *http.Request) {
		w.Header().Set("Location", "/loop2")
		w.WriteHeader(http.StatusFound)
	})
	mux.HandleFunc("/loop2", func(w http.ResponseWriter, r *http.Request) {
		w.Header().Set("Location", "/loop1")
		w.WriteHeader(http.StatusFound)
	})
	mux.HandleFunc("/page", func(w http.ResponseWriter, r *http.Request) {
		w.Header().Add("Link", `</app.css>; rel=preload; as=style, </blocked.js>; rel=preload; as=script, </hero.png>; rel=preload; as=image`)
		w.Header().Set("Content-Security-Policy", "default-src 'self'; script-src 'none'")
		w.Write([]byte("<html>page-ok</html>"))
	})
	mux.HandleFunc("/app.css", func(w http.ResponseWriter, r *http.Request) {
		w.Write([]byte("body{color:green}"))
	})
	mux.HandleFunc("/blocked.js", func(w http.ResponseWriter, r *http.Request) {
		w.Write([]byte("console.log('should-not-preload')"))
	})
	mux.HandleFunc("/hero.png", func(w http.ResponseWriter, r *http.Request) {
		w.Write([]byte("PNGDATA"))
	})
	mux.HandleFunc("/dns-query", func(w http.ResponseWriter, r *http.Request) {
		dohHits.Add(1)
		q, _ := io.ReadAll(r.Body)
		ans := buildDnsResponse(q)
		if ans == nil {
			w.WriteHeader(http.StatusBadRequest)
			return
		}
		w.Header().Set("Content-Type", "application/dns-message")
		w.Write(ans)
	})
	mux.HandleFunc("/clienthello", func(w http.ResponseWriter, r *http.Request) {
		capture.mu.Lock()
		rep := capture.report
		capture.mu.Unlock()
		w.Header().Set("Content-Type", "application/json")
		json.NewEncoder(w).Encode(rep)
	})

	handler := http.HandlerFunc(func(w http.ResponseWriter, r *http.Request) {
		if r.Method == http.MethodConnect {
			// HTTP/2 CONNECT bidirectional echo tunnel!
			w.WriteHeader(http.StatusOK)
			if f, ok := w.(http.Flusher); ok {
				f.Flush()
			}
			buf := make([]byte, 4096)
			for {
				n, err := r.Body.Read(buf)
				if n > 0 {
					w.Write(append([]byte("ECHO:"), buf[:n]...))
					if f, ok := w.(http.Flusher); ok {
						f.Flush()
					}
					if bytes.Contains(buf[:n], []byte("ping-tunnel")) {
						return
					}
				}
				if err != nil {
					return
				}
			}
		}
		mux.ServeHTTP(w, r)
	})

	rawLn, err := net.Listen("tcp", "127.0.0.1:0")
	if err != nil {
		panic(err)
	}
	capture.Listener = rawLn
	tlsCfg := &tls.Config{
		Certificates: []tls.Certificate{cert},
		NextProtos:   []string{"h2", "http/1.1"},
	}
	tlsLn := tls.NewListener(capture, tlsCfg)
	srv := &http.Server{Handler: handler}
	go srv.Serve(tlsLn)
	return rawLn.Addr().(*net.TCPAddr).Port, srv
}

func startH1OnlyServer(cert tls.Certificate) (int, *http.Server) {
	mux := http.NewServeMux()
	mux.HandleFunc("/h1-fixed", func(w http.ResponseWriter, r *http.Request) {
		body := []byte("http1-fixed-ok")
		w.Header().Set("Content-Length", fmt.Sprintf("%d", len(body)))
		w.Write(body)
	})
	mux.HandleFunc("/h1-chunked", func(w http.ResponseWriter, r *http.Request) {
		flusher, _ := w.(http.Flusher)
		w.Header().Set("X-Proto", r.Proto)
		for _, part := range []string{"chunk-one-", "chunk-two-", "chunk-three"} {
			w.Write([]byte(part))
			if flusher != nil {
				flusher.Flush()
			}
		}
	})
	rawLn, _ := net.Listen("tcp", "127.0.0.1:0")
	tlsCfg := &tls.Config{
		Certificates: []tls.Certificate{cert},
		NextProtos:   []string{"http/1.1"},
	}
	tlsLn := tls.NewListener(rawLn, tlsCfg)
	srv := &http.Server{
		Handler:      mux,
		TLSNextProto: map[string]func(*http.Server, *tls.Conn, http.Handler){}, // Disable H2
	}
	go srv.Serve(tlsLn)
	return rawLn.Addr().(*net.TCPAddr).Port, srv
}

func startSimpleTlsServer(cert tls.Certificate) int {
	rawLn, _ := net.Listen("tcp", "127.0.0.1:0")
	tlsCfg := &tls.Config{
		Certificates: []tls.Certificate{cert},
		NextProtos:   []string{"h2", "http/1.1"},
	}
	tlsLn := tls.NewListener(rawLn, tlsCfg)
	go func() {
		for {
			c, err := tlsLn.Accept()
			if err != nil {
				return
			}
			go func(conn net.Conn) {
				defer conn.Close()
				_ = conn.(*tls.Conn).Handshake()
				io.Copy(io.Discard, conn)
			}(c)
		}
	}()
	return rawLn.Addr().(*net.TCPAddr).Port
}

func main() {
	outDir := os.Args[1]
	trustedCA, trustedKey, trustedDER := genCA("Necko Test Root CA")
	rogueCA, rogueKey, _ := genCA("Necko Rogue Root CA")

	pemBytes := pem.EncodeToMemory(&pem.Block{Type: "CERTIFICATE", Bytes: trustedDER})
	os.WriteFile(filepath.Join(outDir, "ca.pem"), pemBytes, 0644)

	validLeaf := genLeaf(trustedCA, trustedKey, []string{"localhost", "doh-target.test"}, false)
	wrongHostLeaf := genLeaf(trustedCA, trustedKey, []string{"wrong.example.test"}, false)
	rogueLeaf := genLeaf(rogueCA, rogueKey, []string{"localhost"}, false)
	mustStapleLeaf := genLeaf(trustedCA, trustedKey, []string{"localhost"}, true)

	capture := &helloCaptureListener{}
	var dohHits, cacheHits, revalHits atomic.Int64
	h2Port, _ := startH2Server(validLeaf, capture, &dohHits, &cacheHits, &revalHits)
	h1Port, _ := startH1OnlyServer(validLeaf)
	wrongHostPort := startSimpleTlsServer(wrongHostLeaf)
	roguePort := startSimpleTlsServer(rogueLeaf)
	mustStaplePort := startSimpleTlsServer(mustStapleLeaf)

	info := map[string]int{
		"h2_port":          h2Port,
		"h1_port":          h1Port,
		"wrong_host_port":  wrongHostPort,
		"rogue_port":       roguePort,
		"must_staple_port": mustStaplePort,
	}
	b, _ := json.Marshal(info)
	fmt.Println(string(b))

	// Wait until stdin closes
	bufio.NewReader(os.Stdin).ReadString('\n')
}
'''

CPP_DRIVER_SRC = r'''#include <cassert>
#include <cstdint>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

#include "necko.h"
#include "necko_client.h"
#include "necko_tls.h"

static void Check(bool cond, const char* msg) {
  if (!cond) {
    throw std::runtime_error(std::string("ASSERT FAILED: ") + msg);
  }
}

int main(int argc, char** argv) {
  if (argc != 7) {
    std::cerr << "usage: driver <nss_db> <h2_port> <h1_port> <wrong_port> <rogue_port> <must_staple_port>\n";
    return 2;
  }
  const std::string db = argv[1];
  const uint16_t h2Port = static_cast<uint16_t>(std::stoi(argv[2]));
  const uint16_t h1Port = static_cast<uint16_t>(std::stoi(argv[3]));
  const uint16_t wrongPort = static_cast<uint16_t>(std::stoi(argv[4]));
  const uint16_t roguePort = static_cast<uint16_t>(std::stoi(argv[5]));
  const uint16_t mustStaplePort = static_cast<uint16_t>(std::stoi(argv[6]));

  try {
    necko::TrustStore trust(db);

    // 1. Official CertVerifier + mozpkix rejection tests
    std::cout << "[1/6] Testing official CertVerifier + mozpkix policy checks...\n";
    {
      bool rejectedRogue = false;
      try {
        necko::TlsConnection c(trust, "localhost", roguePort, {"127.0.0.1"});
      } catch (const std::exception&) {
        rejectedRogue = true;
      }
      Check(rejectedRogue, "untrusted CA must be rejected by official CertVerifier");

      bool rejectedHost = false;
      try {
        necko::TlsConnection c(trust, "localhost", wrongPort, {"127.0.0.1"});
      } catch (const std::exception&) {
        rejectedHost = true;
      }
      Check(rejectedHost, "hostname mismatch must be rejected by official mozpkix");

      bool rejectedMustStaple = false;
      try {
        necko::TlsConnection c(trust, "localhost", mustStaplePort, {"127.0.0.1"});
      } catch (const std::exception&) {
        rejectedMustStaple = true;
      }
      Check(rejectedMustStaple, "Must-Staple cert without OCSP staple must be rejected");
    }

    // 2. Official Http2Session: GET + POST + CONNECT tunnel + 13 MiB flow control + >20 KiB CONTINUATION
    std::cout << "[2/6] Testing official Http2Session (GET + POST + CONNECT + 13 MiB + CONTINUATION)...\n";
    {
      necko::TlsConnection tls(trust, "localhost", h2Port, {"127.0.0.1"});
      Check(tls.NegotiatedAlpn() == "h2", "ALPN must negotiate h2");
      necko::Session sess;
      std::string auth = "localhost:" + std::to_string(h2Port);

      uint32_t sGet = sess.Get(auth, "/hello");
      uint32_t sPost = sess.Post(auth, "/echo", {{"content-type", "application/octet-stream"}});
      uint32_t sLarge = sess.Get(auth, "/large");
      uint32_t sCont = sess.Get(auth, "/bigheaders");
      uint32_t sConn = sess.Connect("tunnel.example:443");

      std::string postPayload(4096, 'P');
      size_t postOff = 0;
      bool tunnelOpen = false;
      bool tunnelSent = false;
      std::string getBody, postBody, largeBody, contBody, tunnelBody;
      bool getDone = false, postDone = false, largeDone = false, contDone = false, tunnelDone = false;

      while (!(getDone && postDone && largeDone && contDone && tunnelDone)) {
        while (postOff < postPayload.size()) {
          size_t n = sess.Write(sPost, std::string_view(postPayload).substr(postOff), true);
          if (n == 0) break;
          postOff += n;
        }
        if (tunnelOpen && !tunnelSent) {
          size_t n = sess.Write(sConn, "ping-tunnel", true);
          if (n == 11) tunnelSent = true;
        }
        auto out = sess.TakeOutput();
        if (!out.empty()) tls.WriteAll(out);
        std::string in;
        try {
          in = tls.Read();
        } catch (const std::exception& e) {
          std::cerr << "H2 state on read error: get=" << getDone << "(" << getBody.size()
                    << ") post=" << postDone << "(" << postBody.size()
                    << ", off=" << postOff << ") large=" << largeDone << "(" << largeBody.size()
                    << ") cont=" << contDone << "(" << contBody.size()
                    << ") tunnel=" << tunnelDone << "(open=" << tunnelOpen
                    << ", sent=" << tunnelSent << ", body=" << tunnelBody.size() << ")\n";
          throw;
        }
        if (in.empty()) {
          throw std::runtime_error("unexpected EOF on H2 connection");
        }
        sess.Feed(in);
        for (auto& ev : sess.TakeEvents()) {
          if (ev.stream == sGet) {
            if (ev.kind == necko::Event::Data) getBody += ev.bytes;
            if (ev.kind == necko::Event::End) getDone = true;
          } else if (ev.stream == sPost) {
            if (ev.kind == necko::Event::Data) postBody += ev.bytes;
            if (ev.kind == necko::Event::End) postDone = true;
          } else if (ev.stream == sLarge) {
            if (ev.kind == necko::Event::Data) largeBody += ev.bytes;
            if (ev.kind == necko::Event::End) largeDone = true;
          } else if (ev.stream == sCont) {
            if (ev.kind == necko::Event::Data) contBody += ev.bytes;
            if (ev.kind == necko::Event::End) contDone = true;
          } else if (ev.stream == sConn) {
            if (ev.kind == necko::Event::HeadersReceived && ev.code == 200) tunnelOpen = true;
            if (ev.kind == necko::Event::Data) tunnelBody += ev.bytes;
            if (ev.kind == necko::Event::End) tunnelDone = true;
          }
        }
      }
      Check(sess.ReceivedSettings(), "Http2Session must have received server SETTINGS");
      Check(getBody == "hello-from-official-h2", "H2 GET mismatch");
      Check(postBody == postPayload, "H2 POST streaming upload mismatch");
      Check(largeBody.size() == 13u * 1024u * 1024u, "13 MiB H2 flow control download size mismatch");
      Check(contBody == "continuation-ok", "H2 CONTINUATION response mismatch");
      Check(tunnelBody == "ECHO:ping-tunnel", "H2 CONNECT tunnel bidirectional echo mismatch");
    }

    // 3. Official HTTP/1.1 fallback (nsHttpRequestHead + nsHttpResponseHead + nsHttpChunkedDecoder)
    std::cout << "[3/6] Testing official HTTP/1.1 fallback (Content-Length + Chunked Decoder)...\n";
    {
      necko::Client client(trust);
      necko::Origin h1Origin{"localhost", h1Port};
      auto r1 = client.Get(h1Origin, {"/h1-fixed"});
      Check(r1.status == 200 && r1.body == "http1-fixed-ok", "HTTP/1.1 Content-Length mismatch");
      auto r2 = client.Get(h1Origin, {"/h1-chunked"});
      Check(r2.status == 200 && r2.body == "chunk-one-chunk-two-chunk-three",
            "HTTP/1.1 nsHttpChunkedDecoder mismatch");
    }

    // 4. Official DNSPacket + HTTPSSVC DoH (A + HTTPS RR + strict failure + optional fallback)
    std::cout << "[4/6] Testing official DNSPacket + HTTPSSVC DoH...\n";
    {
      necko::ClientOptions opts;
      opts.doh.resolver = {"localhost", h2Port};
      opts.doh.path = "/dns-query";
      opts.doh.bootstrapAddress = "127.0.0.1";
      opts.doh.systemOnTransportFailure = false;
      necko::Client dohClient(trust, opts);
      auto r = dohClient.Get({"doh-target.test", h2Port}, {"/hello"});
      Check(r.status == 200 && r.body == "hello-from-official-h2", "DoH resolution + fetch failed");

      // Strict DoH failure when resolver is unreachable
      necko::ClientOptions brokenStrict;
      brokenStrict.doh.resolver = {"localhost", 1};
      brokenStrict.doh.bootstrapAddress = "127.0.0.1";
      brokenStrict.doh.systemOnTransportFailure = false;
      necko::Client strictClient(trust, brokenStrict);
      bool failedStrict = false;
      try {
        strictClient.Get({"localhost", h2Port}, {"/hello"});
      } catch (const std::exception&) {
        failedStrict = true;
      }
      Check(failedStrict, "strict DoH must fail on transport error");

      // Fallback to system DNS on transport failure when opted-in
      necko::ClientOptions brokenFallback = brokenStrict;
      brokenFallback.doh.systemOnTransportFailure = true;
      necko::Client fbClient(trust, brokenFallback);
      auto rf = fbClient.Get({"localhost", h2Port}, {"/hello"});
      Check(rf.status == 200 && rf.body == "hello-from-official-h2",
            "DoH transport fallback to system DNS failed");
    }

    // 5. Official HTTP Cache (nsHttpResponseHead + CacheControlParser), Redirects, Preload (ParseLinkHeader + CSP)
    std::cout << "[5/6] Testing official HTTP cache, redirects, and ParseLinkHeader preload...\n";
    {
      necko::Client client(trust);
      necko::Origin origin{"localhost", h2Port};

      auto c1 = client.Get(origin, {"/cached"});
      auto c2 = client.Get(origin, {"/cached"});
      Check(c1.source == necko::Response::Network, "first /cached should hit network");
      Check(c2.source == necko::Response::FreshCache && c2.body == c1.body,
            "second /cached should hit FreshCache via official nsHttpResponseHead");

      auto rv1 = client.Get(origin, {"/reval"});
      auto rv2 = client.Get(origin, {"/reval"});
      Check(rv1.source == necko::Response::Network && rv1.body == "reval-body", "first /reval failed");
      Check(rv2.source == necko::Response::Revalidated && rv2.body == "reval-body",
            "second /reval must 304-revalidate via official nsHttpResponseHead::UpdateHeaders");

      auto ns1 = client.Get(origin, {"/nostore"});
      auto ns2 = client.Get(origin, {"/nostore"});
      Check(ns1.source == necko::Response::Network && ns1.body == "nostore-1" &&
                ns2.source == necko::Response::Network && ns2.body == "nostore-2",
            "no-store must not be cached");

      auto v1 = client.Get(origin, {"/vary", 0, false, {{"X-Variant", "A"}}});
      auto v2 = client.Get(origin, {"/vary", 0, false, {{"X-Variant", "B"}}});
      Check(v1.body == "variant=A" && v2.body == "variant=B" && v2.source == necko::Response::Network,
            "Vary header must isolate cache entries");

      // Redirect chain + Link preload + CSP enforcement
      auto page = client.Load(origin, {"/redir1"});
      Check(page.finalPath == "/page", "redirect chain should end at /page");
      Check(page.document.body == "<html>page-ok</html>", "page body mismatch");
      Check(page.preloads.size() == 2,
            "official ParseLinkHeader + CSP should preload /app.css and /hero.png (skipping CSP-blocked /blocked.js)");
      Check(page.preloads[0].first == "/app.css" && page.preloads[0].second.body == "body{color:green}",
            "first preload should be /app.css (highest official UrgencyFromCoSFlags priority)");
      Check(page.preloads[1].first == "/hero.png" && page.preloads[1].second.body == "PNGDATA",
            "second preload should be /hero.png");

      bool caughtLoop = false;
      try {
        client.Load(origin, {"/loop1"});
      } catch (const std::exception&) {
        caughtLoop = true;
      }
      Check(caughtLoop, "redirect loop must be rejected");

      // Fetch captured ClientHello JSON report and print it for Python verification
      auto ch = client.Get(origin, {"/clienthello"});
      Check(ch.status == 200, "/clienthello report fetch failed");
      std::cout << "CLIENTHELLO_JSON=" << ch.body << "\n";
    }

    std::cout << "[6/6] C++ driver assertions PASSED!\n";
    return 0;
  } catch (const std::exception& e) {
    std::cerr << "DRIVER ERROR: " << e.what() << "\n";
    return 1;
  }
}
'''


def find_go() -> str:
    for cand in (
        shutil.which("go"),
        str(Path.home() / ".local/bin/go"),
        "/usr/local/go/bin/go",
    ):
        if cand and Path(cand).is_file():
            return cand
    raise RuntimeError("Go compiler not found (needed for local TLS/H2/H1/DoH test server)")


def assert_firefox_clienthello(report: dict):
    print("Captured Firefox 160.0.1 ClientHello:", json.dumps(report))
    assert 0x0304 in report["supported_vers"] and 0x0303 in report["supported_vers"], \
        f"Expected TLS 1.3 + 1.2 in supported_versions, got {report['supported_vers']}"

    ciphers = report["ciphers"]
    # Official Firefox 160.0.1 starts with TLS 1.3 suites followed by ECDHE GCM/ChaCha20
    expected_prefix = [0x1301, 0x1303, 0x1302]
    assert ciphers[:3] == expected_prefix, f"Expected Firefox TLS 1.3 cipher prefix {expected_prefix}, got {ciphers[:6]}"
    for req_c in (0xc02b, 0xc02f, 0xcca9, 0xcca8, 0xc02c, 0xc030):
        assert req_c in ciphers, f"Missing official Firefox TLS 1.2 cipher 0x{req_c:04x}"

    groups = report["groups"]
    assert groups[:3] == [0x11ec, 0x001d, 0x0017], \
        f"Expected Firefox named groups [mlkem768x25519(0x11ec), x25519(0x1d), p256(0x17)], got {[hex(g) for g in groups]}"

    key_shares = report["key_shares"]
    assert key_shares == [0x11ec, 0x001d, 0x0017], \
        f"Expected 3 Firefox key shares (SSL_SendAdditionalKeyShares=2 -> mlkem768x25519+x25519+p256), got {[hex(g) for g in key_shares]}"

    cert_comp = report["cert_comp"]
    assert set(cert_comp) >= {1, 2, 3}, f"Expected zlib(1), brotli(2), zstd(3) cert compression, got {cert_comp}"

    assert report["has_grease_ech"], "Expected GREASE ECH extension (0xfe0d)"
    assert report["has_ocsp"], "Expected OCSP status_request extension (0x0005)"
    assert report["has_sct"], "Expected signed_certificate_timestamp extension (0x0012)"
    assert report["alpn"] == ["h2", "http/1.1"], f"Expected ALPN ['h2', 'http/1.1'], got {report['alpn']}"
    assert len(report["sig_algs"]) >= 11, f"Expected official Firefox signature schemes, got {report['sig_algs']}"
    print("✓ Real Firefox 160.0.1 ClientHello fingerprint verified!")


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--stage", required=True)
    ap.add_argument("--prefix", required=True)
    args = ap.parse_args()

    stage = Path(args.stage).resolve()
    prefix = Path(args.prefix).resolve()
    is_win = os.name == "nt"
    exe_ext = ".exe" if is_win else ""
    dist = stage / "dist"
    dist_bin = dist / "bin"

    work = Path(tempfile.mkdtemp(prefix="necko-verify-", dir=CACHE))
    try:
        # 1. Build Go test server
        go_bin = find_go()
        go_src = work / "server.go"
        go_src.write_text(GO_SERVER_SRC, encoding="utf-8")
        srv_bin = work / f"test-server{exe_ext}"
        subprocess.run([go_bin, "build", "-o", str(srv_bin), str(go_src)], cwd=work, check=True)

        # 2. Build C++ verification driver linked against libnecko.a
        drv_src = work / "driver.cpp"
        drv_src.write_text(CPP_DRIVER_SRC, encoding="utf-8")
        drv_bin = work / f"necko-verify-driver{exe_ext}"
        cxx = os.environ.get("CXX", "g++")
        headers = dist / "include" if is_win else NECKO / "include"
        libraries = dist / "lib" if is_win else prefix / "lib"
        necko_lib = (libraries if is_win else stage) / "libnecko.a"
        link_cmd = [
            cxx,
            "-std=c++20",
            "-O2",
            f"-I{headers}",
            str(drv_src),
            str(necko_lib),
            f"-L{libraries}",
        ]
        if not is_win:
            link_cmd.append(f"-Wl,-rpath,{libraries}")
        link_cmd += [
            "-lssl3", "-lnss3", "-lnssutil3", "-lsmime3", "-lplc4", "-lplds4", "-lnspr4",
            str(libraries / "libmoz_zlib.a"),
            str(libraries / "libmoz_brotlidec.a"),
            str(libraries / "libmoz_zstddec.a"),
        ]
        if is_win:
            link_cmd += ["-lws2_32", "-lwinmm", "-lcrypt32", "-lpthread"]
        else:
            link_cmd += ["-lpthread", "-ldl", "-lm"]
        link_cmd += ["-o", str(drv_bin)]
        subprocess.run(link_cmd, check=True)

        # 3. Start Go server and initialize temporary NSS SQL DB with test CA
        proc = subprocess.Popen(
            [str(srv_bin), str(work)],
            stdin=subprocess.PIPE,
            stdout=subprocess.PIPE,
            stderr=subprocess.PIPE,
            text=True,
        )
        try:
            ports_line = proc.stdout.readline().strip()
            if not ports_line:
                err = proc.stderr.read()
                raise RuntimeError(f"Go test server failed to start: {err}")
            ports = json.loads(ports_line)
            print("Test server ports:", ports)

            nss_db = work / "nssdb"
            nss_db.mkdir()
            certutil = dist_bin / f"certutil{exe_ext}" if is_win else prefix / "bin" / "certutil"
            env = os.environ.copy()
            if is_win:
                system_root = Path(os.environ["SystemRoot"])
                env["PATH"] = os.pathsep.join(map(str, (dist_bin, system_root / "System32", system_root)))
                env.pop("NECKO_NSS_LIB_DIR", None)
            else:
                env["LD_LIBRARY_PATH"] = str(prefix / "lib") + (
                    ":" + env["LD_LIBRARY_PATH"] if env.get("LD_LIBRARY_PATH") else ""
                )
            subprocess.run(
                [str(certutil), "-N", "-d", f"sql:{nss_db}", "--empty-password"],
                env=env,
                check=True,
            )
            subprocess.run(
                [str(certutil), "-A", "-d", f"sql:{nss_db}", "-n", "Necko Test Root CA",
                 "-t", "C,,", "-i", str(work / "ca.pem")],
                env=env,
                check=True,
            )

            # 4. Run C++ integration driver
            res = subprocess.run(
                [
                    str(drv_bin),
                    f"sql:{nss_db}",
                    str(ports["h2_port"]),
                    str(ports["h1_port"]),
                    str(ports["wrong_host_port"]),
                    str(ports["rogue_port"]),
                    str(ports["must_staple_port"]),
                ],
                env=env,
                capture_output=True,
                text=True,
            )
            print(res.stdout)
            if res.stderr:
                print(res.stderr, file=sys.stderr)
            if res.returncode != 0:
                raise RuntimeError(f"C++ verification driver failed with code {res.returncode}")

            # Extract & validate captured ClientHello JSON
            ch_line = [ln for ln in res.stdout.splitlines() if ln.startswith("CLIENTHELLO_JSON=")]
            assert ch_line, "Missing CLIENTHELLO_JSON output from driver"
            report = json.loads(ch_line[0].split("=", 1)[1])
            assert_firefox_clienthello(report)

            # 5. Verify necko-get CLI (single resource + --page + HTTP/1.1 fallback)
            cli = dist_bin / f"necko-get{exe_ext}"
            r_single = subprocess.run(
                [str(cli), f"sql:{nss_db}", "localhost", str(ports["h2_port"]), "/hello"],
                env=env,
                capture_output=True,
                text=True,
                check=True,
            )
            assert r_single.stdout == "hello-from-official-h2", f"necko-get single mismatch: {r_single.stdout!r}"

            r_page = subprocess.run(
                [str(cli), "--page", f"sql:{nss_db}", "localhost", str(ports["h2_port"]), "/redir1"],
                env=env,
                capture_output=True,
                text=True,
                check=True,
            )
            assert r_page.stdout == "<html>page-ok</html>", f"necko-get --page mismatch: {r_page.stdout!r}"
            assert "2 preload(s)" in r_page.stderr, f"Expected 2 preloads in stderr, got: {r_page.stderr!r}"

            r_h1 = subprocess.run(
                [str(cli), f"sql:{nss_db}", "localhost", str(ports["h1_port"]), "/h1-chunked"],
                env=env,
                capture_output=True,
                text=True,
                check=True,
            )
            assert r_h1.stdout == "chunk-one-chunk-two-chunk-three", f"necko-get HTTP/1.1 mismatch: {r_h1.stdout!r}"
            print("✓ necko-get CLI (H2 single, --page redirect+preload, HTTP/1.1 chunked) verified!")
            print("=== ALL VERIFICATION SUITES PASSED ===")
        finally:
            try:
                proc.stdin.write("\n")
                proc.stdin.flush()
            except Exception:
                pass
            proc.terminate()
            try:
                proc.wait(timeout=3)
            except Exception:
                proc.kill()
    finally:
        shutil.rmtree(work, ignore_errors=True)


if __name__ == "__main__":
    main()
