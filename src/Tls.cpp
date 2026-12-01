#include "necko_tls.h"

#include <cert.h>
#include <nss.h>
#include <prerror.h>
#include <prinit.h>
#include <prio.h>
#include <prnetdb.h>
#include <secerr.h>
#include <ssl.h>
#include <sslerr.h>
#include <sslexp.h>
#include <sslproto.h>

#include <algorithm>
#include <cstdint>
#include <cstring>
#include <filesystem>
#include <mutex>
#include <stdexcept>
#include <string>
#include <vector>

#include "CertVerifier.h"
#include "NSSCertDBTrustDomain.h"
#include "NSSSocketControl.h"
#include "ScopedNSSTypes.h"
#include "mozilla/StaticPrefs_security.h"
#include "mozpkix/pkixnss.h"
#include "mozpkix/pkixutil.h"
#include "nsNSSComponent.h"
#include "nsNSSIOLayer.h"

namespace mozilla::psm {
void MarkNSSInitialized(bool v);
}

namespace necko {
namespace {

constexpr PRIntervalTime kConnectTimeout = 15;
constexpr PRIntervalTime kIoTimeout = 30;

std::mutex gNssMutex;
std::string gInitializedDb;
std::shared_ptr<mozilla::psm::CertVerifier> gVerifier;

std::string FormatPrError(const char* prefix) {
  PRErrorCode err = PR_GetError();
  const char* name = PR_ErrorToName(err);
  std::string out(prefix);
  out += ": ";
  if (name) {
    out += name;
  } else {
    out += std::to_string(err);
  }
  return out;
}

std::string StripSqlPrefix(const std::string& db) {
  if (db.rfind("sql:", 0) == 0) {
    return db.substr(4);
  }
  return db;
}

void TryLoadBuiltinRoots() {
  // Attempt to load nssckbi from standard runtime locations next to libs.
  std::vector<std::string> dirs;
  if (const char* envDir = std::getenv("NECKO_NSS_LIB_DIR")) {
    if (*envDir) dirs.emplace_back(envDir);
  }
  dirs.emplace_back("");
  for (const auto& d : dirs) {
    if (mozilla::psm::LoadLoadableRoots(nsCString(d.c_str(), d.size()))) {
      return;
    }
  }
}

struct AuthContext {
  std::shared_ptr<mozilla::psm::CertVerifier> verifier;
  std::string hostname;
};

SECStatus OfficialVerifyCertHook(void* arg, PRFileDesc* fd, PRBool /*checkSig*/,
                                 PRBool /*isServer*/) {
  auto* ctx = static_cast<AuthContext*>(arg);
  if (!ctx || !ctx->verifier) {
    PR_SetError(SEC_ERROR_LIBRARY_FAILURE, 0);
    return SECFailure;
  }

  mozilla::UniqueCERTCertificate peerCert(SSL_PeerCertificate(fd));
  if (!peerCert || !peerCert->derCert.data || peerCert->derCert.len == 0) {
    PR_SetError(SSL_ERROR_NO_CERTIFICATE, 0);
    return SECFailure;
  }

  nsTArray<uint8_t> peerBytes;
  peerBytes.AppendElements(peerCert->derCert.data, peerCert->derCert.len);

  mozilla::Maybe<nsTArray<nsTArray<uint8_t>>> extraCerts;
  mozilla::UniqueCERTCertList chain(SSL_PeerCertificateChain(fd));
  if (chain) {
    nsTArray<nsTArray<uint8_t>> extras;
    for (CERTCertListNode* node = CERT_LIST_HEAD(chain);
         !CERT_LIST_END(node, chain); node = CERT_LIST_NEXT(node)) {
      if (!node->cert || !node->cert->derCert.data ||
          node->cert->derCert.len == 0) {
        continue;
      }
      // Skip leaf if duplicated in chain list.
      if (node->cert->derCert.len == peerCert->derCert.len &&
          std::memcmp(node->cert->derCert.data, peerCert->derCert.data,
                      peerCert->derCert.len) == 0) {
        continue;
      }
      nsTArray<uint8_t> der;
      der.AppendElements(node->cert->derCert.data, node->cert->derCert.len);
      extras.AppendElement(std::move(der));
    }
    if (!extras.IsEmpty()) {
      extraCerts.emplace(std::move(extras));
    }
  }

  mozilla::Maybe<nsTArray<uint8_t>> stapledOcsp;
  const SECItemArray* ocspArray = SSL_PeerStapledOCSPResponses(fd);
  if (ocspArray && ocspArray->len > 0 && ocspArray->items[0].data &&
      ocspArray->items[0].len > 0) {
    nsTArray<uint8_t> ocsp;
    ocsp.AppendElements(ocspArray->items[0].data, ocspArray->items[0].len);
    stapledOcsp.emplace(std::move(ocsp));
  }

  mozilla::Maybe<nsTArray<uint8_t>> sctsFromTls;
  const SECItem* sctItem = SSL_PeerSignedCertTimestamps(fd);
  if (sctItem && sctItem->data && sctItem->len > 0) {
    nsTArray<uint8_t> scts;
    scts.AppendElements(sctItem->data, sctItem->len);
    sctsFromTls.emplace(std::move(scts));
  }

  nsTArray<nsTArray<uint8_t>> builtChain;
  mozilla::pkix::Result rv = ctx->verifier->VerifySSLServerCert(
      peerBytes, mozilla::pkix::Now(), nullptr,
      nsCString(ctx->hostname.data(), ctx->hostname.size()), builtChain,
      /*flags=*/0, extraCerts, stapledOcsp, sctsFromTls);
  if (rv != mozilla::pkix::Success) {
    PR_SetError(mozilla::pkix::MapResultToPRErrorCode(rv), 0);
    return SECFailure;
  }
  return SECSuccess;
}

PRFileDesc* ConnectTcp(const std::string& host, uint16_t port,
                       const std::vector<std::string>& addresses) {
  std::vector<PRNetAddr> targets;
  if (!addresses.empty()) {
    for (const auto& ip : addresses) {
      PRNetAddr addr{};
      if (PR_StringToNetAddr(ip.c_str(), &addr) == PR_SUCCESS) {
        if (addr.raw.family == PR_AF_INET) {
          addr.inet.port = PR_htons(port);
        } else if (addr.raw.family == PR_AF_INET6) {
          addr.ipv6.port = PR_htons(port);
        }
        targets.push_back(addr);
      }
    }
    if (targets.empty()) {
      throw std::runtime_error("no valid numeric address supplied for " + host);
    }
  } else {
    PRAddrInfo* ai = PR_GetAddrInfoByName(
        host.c_str(), PR_AF_UNSPEC, PR_AI_ADDRCONFIG | PR_AI_NOCANONNAME);
    if (ai) {
      void* iter = nullptr;
      PRNetAddr addr{};
      while ((iter = PR_EnumerateAddrInfo(iter, ai, port, &addr)) != nullptr) {
        targets.push_back(addr);
      }
      PR_FreeAddrInfo(ai);
    }
    if (targets.empty() && host == "localhost") {
      PRNetAddr lo{};
      if (PR_StringToNetAddr("127.0.0.1", &lo) == PR_SUCCESS) {
        lo.inet.port = PR_htons(port);
        targets.push_back(lo);
      }
    }
    if (targets.empty()) {
      throw std::runtime_error("DNS lookup failed for " + host);
    }
  }

  PRErrorCode lastErr = PR_CONNECT_REFUSED_ERROR;
  for (const auto& addr : targets) {
    PRFileDesc* sock = PR_OpenTCPSocket(addr.raw.family);
    if (!sock) {
      lastErr = PR_GetError();
      continue;
    }
    PRSocketOptionData opt{};
    opt.option = PR_SockOpt_NoDelay;
    opt.value.no_delay = PR_TRUE;
    PR_SetSocketOption(sock, &opt);

    if (PR_Connect(sock, &addr, PR_SecondsToInterval(kConnectTimeout)) ==
        PR_SUCCESS) {
      return sock;
    }
    lastErr = PR_GetError();
    PR_Close(sock);
  }
  PR_SetError(lastErr, 0);
  throw std::runtime_error(FormatPrError("TCP connect failed"));
}

}  // namespace

struct TrustStore::Impl {
  std::string dbDir;
  std::shared_ptr<mozilla::psm::CertVerifier> verifier;
};

TrustStore::TrustStore(const std::string& nssDatabase)
    : impl(std::make_shared<Impl>()) {
  std::lock_guard<std::mutex> lock(gNssMutex);
  std::string dir = StripSqlPrefix(nssDatabase);
  if (dir.empty()) {
    throw std::invalid_argument("NSS database directory must not be empty");
  }

  if (!gVerifier) {
    PR_Init(PR_USER_THREAD, PR_PRIORITY_NORMAL, 0);
    SECStatus srv = mozilla::psm::InitializeNSS(
        nsCString(dir.data(), dir.size()), mozilla::psm::NSSDBConfig::ReadOnly,
        mozilla::psm::PKCS11DBConfig::LoadModules);
    if (srv != SECSuccess) {
      throw std::runtime_error(FormatPrError("InitializeNSS failed"));
    }
    mozilla::psm::MarkNSSInitialized(true);

    nsresult rv = mozilla::psm::CommonInit();
    if (NS_FAILED(rv)) {
      throw std::runtime_error("official nsNSSComponent CommonInit failed");
    }

    TryLoadBuiltinRoots();

    mozilla::psm::CertVerifier::CertificateTransparencyConfig ctConfig(
        mozilla::psm::GetCertificateTransparencyMode(), nsCString(),
        nsTArray<CopyableTArray<uint8_t>>());
    nsTArray<EnterpriseCert> emptyEnterprise;
    gVerifier = std::make_shared<mozilla::psm::CertVerifier>(
        mozilla::psm::CertVerifier::ocspOff,
        mozilla::psm::CertVerifier::ocspRelaxed,
        mozilla::TimeDuration::FromSeconds(2.0),
        mozilla::TimeDuration::FromSeconds(10.0),
        mozilla::StaticPrefs::security_pki_cert_short_lifetime_in_days(),
        std::move(ctConfig), mozilla::psm::CRLiteMode::Disabled,
        emptyEnterprise);
    gInitializedDb = dir;
  } else if (gInitializedDb != dir) {
    throw std::runtime_error(
        "NSS is already initialized with a different database: " +
        gInitializedDb);
  }

  impl->dbDir = dir;
  impl->verifier = gVerifier;
}

struct TlsConnection::Impl {
  std::shared_ptr<TrustStore::Impl> trust;
  PRFileDesc* fd = nullptr;
  NSSSocketControl socketControl;
  AuthContext authCtx;
  std::string alpn;
  bool echAccepted = false;
  std::string retryEchConfig;

  ~Impl() {
    if (fd) {
      PR_Close(fd);
      fd = nullptr;
    }
  }
};

TlsConnection::TlsConnection(const TrustStore& trust,
                             const std::string& hostname, uint16_t port)
    : TlsConnection(trust, hostname, port, {}, {}) {}

TlsConnection::TlsConnection(const TrustStore& trust,
                             const std::string& hostname, uint16_t port,
                             const std::vector<std::string>& addresses)
    : TlsConnection(trust, hostname, port, addresses, {}) {}

TlsConnection::TlsConnection(const TrustStore& trust,
                             const std::string& hostname, uint16_t port,
                             const std::vector<std::string>& addresses,
                             std::string_view echConfig)
    : impl(std::make_unique<Impl>()) {
  if (!trust.impl || !trust.impl->verifier) {
    throw std::invalid_argument("invalid TrustStore");
  }
  impl->trust = trust.impl;

  PRFileDesc* tcp = ConnectTcp(hostname, port, addresses);
  PRFileDesc* ssl = SSL_ImportFD(nullptr, tcp);
  if (!ssl) {
    PR_Close(tcp);
    throw std::runtime_error(FormatPrError("SSL_ImportFD failed"));
  }
  impl->fd = ssl;

  impl->socketControl.mPeerId.Assign(hostname.data(), hostname.size());
  impl->socketControl.mPeerId.Append(':');
  impl->socketControl.mPeerId.AppendInt(static_cast<uint32_t>(port));

  // Apply official Firefox 160.0.1 nsSSLIOLayerSetOptions verbatim:
  // TLS 1.3 compat mode, version range, GREASE ECH, ML-KEM768X25519 + X25519 +
  // P256/384/521 named groups, additional key shares, zlib/brotli/zstd cert
  // compression, official signature schemes, OCSP stapling, SCT.
  nsresult rv = mozilla::psm::ApplyOfficialSSLOptions(
      ssl, /*forSTARTTLS=*/false, /*haveProxy=*/false, hostname.c_str(),
      static_cast<int32_t>(port), &impl->socketControl);
  if (NS_FAILED(rv)) {
    throw std::runtime_error("official nsSSLIOLayerSetOptions failed");
  }

  if (SSL_SetURL(ssl, hostname.c_str()) != SECSuccess) {
    throw std::runtime_error(FormatPrError("SSL_SetURL failed"));
  }

  if (!echConfig.empty()) {
    if (SSL_SetClientEchConfigs(
            ssl, reinterpret_cast<const PRUint8*>(echConfig.data()),
            static_cast<unsigned int>(echConfig.size())) != SECSuccess) {
      throw std::runtime_error(FormatPrError("SSL_SetClientEchConfigs failed"));
    }
    impl->socketControl.UpdateEchExtensionStatus(EchExtensionStatus::kReal);
  }

  // NSS SSL_SetNextProtoNego moves the first protocol (NPN fallback) to the end
  // when encoding the ALPN extension, so passing ["http/1.1", "h2"] produces
  // Firefox's exact wire ALPN order ["h2", "http/1.1"] (see NSSSocketControl::SetNPNList).
  static const unsigned char kAlpnProtos[] = {
      8, 'h', 't', 't', 'p', '/', '1', '.', '1',
      2, 'h', '2',
  };
  if (SSL_SetNextProtoNego(ssl, kAlpnProtos, sizeof(kAlpnProtos)) !=
      SECSuccess) {
    throw std::runtime_error(FormatPrError("SSL_SetNextProtoNego failed"));
  }

  impl->authCtx.verifier = trust.impl->verifier;
  impl->authCtx.hostname = hostname;
  if (SSL_AuthCertificateHook(ssl, OfficialVerifyCertHook, &impl->authCtx) !=
      SECSuccess) {
    throw std::runtime_error(FormatPrError("SSL_AuthCertificateHook failed"));
  }

  if (SSL_ResetHandshake(ssl, PR_FALSE) != SECSuccess) {
    throw std::runtime_error(FormatPrError("SSL_ResetHandshake failed"));
  }

  if (SSL_ForceHandshakeWithTimeout(ssl, PR_SecondsToInterval(kConnectTimeout)) !=
      SECSuccess) {
    PRErrorCode err = PR_GetError();
    if (err == SSL_ERROR_ECH_RETRY_WITH_ECH) {
      SECItem retryItem{siBuffer, nullptr, 0};
      if (SSL_GetEchRetryConfigs(ssl, &retryItem) == SECSuccess &&
          retryItem.data && retryItem.len > 0) {
        impl->retryEchConfig.assign(
            reinterpret_cast<const char*>(retryItem.data), retryItem.len);
        SECITEM_FreeItem(&retryItem, PR_FALSE);
      }
    }
    PR_SetError(err, 0);
    throw std::runtime_error(FormatPrError("TLS handshake failed"));
  }

  SSLNextProtoState alpnState = SSL_NEXT_PROTO_NO_SUPPORT;
  unsigned char alpnBuf[64];
  unsigned int alpnLen = 0;
  if (SSL_GetNextProto(ssl, &alpnState, alpnBuf, &alpnLen, sizeof(alpnBuf)) ==
          SECSuccess &&
      (alpnState == SSL_NEXT_PROTO_SELECTED ||
       alpnState == SSL_NEXT_PROTO_NEGOTIATED) &&
      alpnLen > 0) {
    impl->alpn.assign(reinterpret_cast<const char*>(alpnBuf), alpnLen);
  }

  SSLChannelInfo chInfo{};
  if (SSL_GetChannelInfo(ssl, &chInfo, sizeof(chInfo)) == SECSuccess &&
      chInfo.length >= offsetof(SSLChannelInfo, echAccepted) +
                           sizeof(chInfo.echAccepted)) {
    impl->echAccepted = chInfo.echAccepted != PR_FALSE;
  }
}

TlsConnection::~TlsConnection() = default;

void TlsConnection::WriteAll(std::string_view bytes) {
  while (!bytes.empty()) {
    PRInt32 n = PR_Send(impl->fd, bytes.data(),
                        static_cast<PRInt32>(std::min<size_t>(bytes.size(), 65536)),
                        0, PR_SecondsToInterval(kIoTimeout));
    if (n <= 0) {
      throw std::runtime_error(FormatPrError("TLS write failed"));
    }
    bytes.remove_prefix(static_cast<size_t>(n));
  }
}

std::string TlsConnection::Read() {
  std::string buf(32768, '\0');
  PRInt32 n = PR_Recv(impl->fd, buf.data(), static_cast<PRInt32>(buf.size()), 0,
                      PR_SecondsToInterval(kIoTimeout));
  if (n < 0) {
    throw std::runtime_error(FormatPrError("TLS read failed"));
  }
  buf.resize(static_cast<size_t>(n));
  return buf;
}

std::string TlsConnection::NegotiatedAlpn() const { return impl->alpn; }
bool TlsConnection::EchAccepted() const { return impl->echAccepted; }
std::string TlsConnection::RetryEchConfig() const {
  return impl->retryEchConfig;
}

}  // namespace necko
