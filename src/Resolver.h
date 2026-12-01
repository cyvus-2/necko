#pragma once
#include <cstdint>
#include <functional>
#include <memory>
#include <string>
#include <vector>

#include "necko_client.h"

namespace necko {

struct ResolvedHost {
  std::vector<std::string> addresses;
  std::string echConfig;
  std::vector<std::string> alpn;
};

// Thin resolver adapter driving official Firefox 160.0.1
// mozilla::net::DNSPacket (EncodeRequest + Decode + ParseHTTPS / HTTPSSVC).
class Resolver {
 public:
  using DohTransport = std::function<Response(const std::string& wireQuery)>;

  explicit Resolver(DnsOverHttps config, DohTransport transport = {});
  ~Resolver();

  ResolvedHost Resolve(const std::string& host, uint16_t port = 443);
  void ClearCache();

 private:
  struct Impl;
  std::unique_ptr<Impl> impl;
};

}  // namespace necko
