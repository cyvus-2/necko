#pragma once
#include <cstdint>
#include <memory>
#include <string>
#include <string_view>
#include <vector>

namespace necko {
// Holds an NSS certificate database + official Mozilla CertVerifier (mozpkix +
// NSSCertDBTrustDomain + OCSPCache + CT). TLS connections retain it.
class TrustStore {
 public:
  explicit TrustStore(const std::string& nssDatabase);

 private:
  struct Impl;
  std::shared_ptr<Impl> impl;
  friend class TlsConnection;
};

// Blocking TLS transport using official Firefox 160.0.1 PSM/NSS configuration
// (nsNSSComponent + nsNSSIOLayer + CertVerifier/mozpkix).
class TlsConnection {
 public:
  TlsConnection(const TrustStore&, const std::string& hostname, uint16_t port);
  // Connect to resolved numeric addresses; hostname remains the TLS identity.
  TlsConnection(const TrustStore&, const std::string& hostname, uint16_t port,
                const std::vector<std::string>& addresses);
  // Connect with optional raw ECHConfigList (e.g. from DNS HTTPS RR).
  TlsConnection(const TrustStore&, const std::string& hostname, uint16_t port,
                const std::vector<std::string>& addresses,
                std::string_view echConfig);
  ~TlsConnection();
  void WriteAll(std::string_view bytes);
  // Empty result indicates an orderly EOF.
  std::string Read();
  // Negotiated ALPN protocol (e.g. "h2", "http/1.1", or "").
  std::string NegotiatedAlpn() const;
  bool EchAccepted() const;
  std::string RetryEchConfig() const;

 private:
  struct Impl;
  std::unique_ptr<Impl> impl;
};
}  // namespace necko
