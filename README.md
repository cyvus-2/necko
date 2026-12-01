# Necko Standalone (Firefox 160.0.1 Official C++ Engine)

Standalone C++20 network stack built directly from **official Mozilla Firefox 160.0.1 (`FIREFOX_160_0_1_RELEASE`)** sources together with Firefox 160.0.1's **own bundled NSPR 4.40, NSS 3.132, zlib, brotli, and zstd**, behind a minimal Gecko/XPCOM compatibility shim (`necko/shim/`) and thin public adapters (`necko/src/`). No XUL, DOM, SpiderMonkey, or hand-written protocol logic.

## Architecture

### Bundled Upstream Runtime (`build_deps.py`)
Built directly from the verified Firefox 160.0.1 release tree:
- **NSPR 4.40** (`nsprpub/`)
- **NSS 3.132** (`security/nss/`, including `libssl3`, `libnss3`, `libsoftokn3`, `libfreeblpriv3`, `libnssckbi`, `certutil`, `shlibsign`)
- **Certificate compression codecs**: `modules/zlib`, `modules/brotli`, `third_party/zstd`

### Complete Official Firefox 160.0.1 C++ Subsystems (`build.py`)
40 completely unmodified official `.cpp` files compiled whole + 3 verbatim official protocol-core units + `StaticPrefList.yaml` codegen (`gen_prefs.py`):

1. **TLS / ClientHello & PSM (`nsNSSComponent.cpp` + `nsNSSIOLayer.cpp` + `EnabledSignatureSchemes.h`)**
   - Exact Firefox 160.0.1 TLS 1.2–1.3 version range & compat mode, `sCipherPrefs` cipher suite table and ordering, `SetKyberPolicy()` (`SEC_OID_MLKEM768X25519`), `SSL_NamedGroupConfig` (`mlkem768x25519`, `x25519`, `secp256r1`, `secp384r1`, `secp521r1`), `SSL_SendAdditionalKeyShares(2)` (3 key shares), GREASE ECH (`0xfe0d`) + real `SSL_SetClientEchConfigs`, certificate compression (`zlib`, `brotli`, `zstd`), official signature schemes, OCSP stapling, SCT, delegated credentials, and ALPN (`["h2", "http/1.1"]`).
2. **Certificate Verification (`mozpkix` + `security/ct` + `security/certverifier`)**
   - Full `CertVerifier`, `NSSCertDBTrustDomain`, `OCSPCache`, `ExtendedValidation`, all 10 `mozpkix` files, and all 9 `security/ct` files hooked directly into `SSL_AuthCertificateHook` (including `TLS Feature: status_request` Must-Staple enforcement).
3. **Full Official HTTP/2 (`netwerk/protocol/http/Http2*.cpp` + `ASpdySession.cpp` + `SimpleBuffer.cpp`)**
   - `Http2Session`, `Http2StreamBase`, `Http2Stream`, `Http2StreamTunnel`, `Http2Compression` (HPACK), `ASpdySession`, `SimpleBuffer` — supporting `GET`, streaming `POST`, `CONNECT` tunnels, flow control, `CONTINUATION`, `PING`, `GOAWAY`, `RST_STREAM`, and RFC 9218 priority urgency.
4. **DNS / DoH (`netwerk/dns/DNSPacket.cpp`, `DNS.cpp`, `HTTPSSVC.cpp`)**
   - Official `DNSPacket::EncodeRequest` & `DNSPacket::Decode` / `ParseHTTPS` for `A`, `AAAA`, `CNAME`, and `HTTPS`/`SVCB` (Type 65 with `ECHConfig` and `ALPN`).
5. **HTTP Core, HTTP/1.1 Fallback, Cache & Preload**
   - `nsHttp.cpp`, `nsHttpHeaderArray.cpp`, `nsHttpRequestHead.cpp`, `nsHttpResponseHead.cpp`, `nsHttpChunkedDecoder.cpp`, `CacheControlParser.cpp`, and verbatim RFC 8288 `ParseLinkHeader` from `netwerk/base/nsNetUtil.cpp`.

## Public API

Headers in `necko/include/`:
- `necko_tls.h`: `TrustStore`, `TlsConnection` (official PSM/NSS + `CertVerifier`, ALPN, optional `ECHConfig`).
- `necko.h`: `Session` (official `Http2Session` / `Http2Stream` / `Http2StreamTunnel`).
- `necko_client.h`: `Client` (connection pool, HTTP/2 + HTTP/1.1 fallback, DoH + HTTPS RR, official `nsHttpResponseHead` caching & 304 revalidation, redirects, `Link` preload).

## Build & Verify

### Linux (`linux-amd64`)
Requires `gcc`/`g++` (C++20), `make`, `python3`, and `go` (for `--verify`). Place the official Firefox 160.0.1 source tarball at `cache/firefox-160.0.1.source.tar.xz` (verified against `upstream.lock` SHA-512):

```bash
python3 necko/build.py --verify
```

Outputs `build/necko-linux-amd64.zip` (`include/`, `lib/`, `bin/necko-get`, `bin/certutil`, runtime `.so` libs, `MPL-2.0.txt`).

### Windows (`windows-amd64`, MSYS2 MinGW-w64 UCRT64 / MINGW64)
Use the same Firefox source archive and `build.py` as Linux. Run from an MSYS2 MINGW64 or UCRT64 shell with the matching MinGW-w64 GCC toolchain, the MSYS `gcc` and `make` packages, native Windows Python 3, and Go (for `--verify`). The MSYS compiler builds the `nsinstall` helper, and the MinGW-w64 compiler builds the Windows binaries.

```bash
python necko/build.py --verify
```

The Windows ZIP contains the public headers in `include/`, link libraries in `lib/`, and `necko-get.exe`, `certutil.exe`, and their runtime DLLs in `bin/`. Verification runs the Windows binaries with the staged DLLs and Windows system directories on `PATH`.

## License

Official Firefox source components are licensed under the **Mozilla Public License 2.0** (`MPL-2.0.txt`).
