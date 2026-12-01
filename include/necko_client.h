#pragma once
#include "necko.h"
#include "necko_tls.h"

namespace necko {
struct Origin {
  std::string host;
  uint16_t port = 443;
};
struct Resource {
  std::string path;
  int priority = 0;  // smaller numbers run first
  bool blocking = false;
  Headers headers;
};
struct Response {
  unsigned status = 0;
  Headers headers;
  std::string body;
  enum Source { Network, FreshCache, Revalidated } source = Network;
};
struct DnsOverHttps {
  Origin resolver;
  std::string path = "/dns-query";
  // Numeric address; resolver.host remains the identity verified by TLS.
  std::string bootstrapAddress;
  bool systemOnTransportFailure = false;
};
struct ClientOptions {
  size_t maxOrigins = 8;
  size_t cacheBytes = 16 * 1024 * 1024;
  size_t maxBatchBytes = 64 * 1024 * 1024;
  size_t concurrentStreams = 8;
  // Empty resolver.host uses NSPR system DNS. Configured DoH is strict by
  // default. Optional fallback applies only to transport failures.
  DnsOverHttps doh;
};
struct PageResources {
  Response document;
  std::vector<std::pair<std::string, Response>> preloads;
  std::string finalPath;
};
// Each instance owns its connection pool, private in-memory cache and resolver.
// Confine to one thread. Results are returned in request order.
class Client {
 public:
  explicit Client(const TrustStore&, ClientOptions = {});
  ~Client();
  Response Get(const Origin&, const Resource&);
  std::vector<Response> Fetch(const Origin&, const std::vector<Resource>&);
  // Follows up to ten same-origin HTTPS redirects, then fetches eligible Link
  // preloads.
  PageResources Load(const Origin&, const Resource&, size_t maxPreloads = 16);
  void ClearCache();

 private:
  struct Impl;
  std::unique_ptr<Impl> impl;
};
}  // namespace necko
