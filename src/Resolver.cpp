#include "Resolver.h"

#include <prnetdb.h>
#ifdef _WIN32
#  include <ws2tcpip.h>
#else
#  include <arpa/inet.h>
#  include <netdb.h>
#  include <sys/socket.h>
#endif

#include <algorithm>
#include <chrono>
#include <cstring>
#include <stdexcept>
#include <unordered_map>

#include "DNSPacket.h"
#include "HTTPSSVC.h"
#include "mozilla/net/DNS.h"
#include "nsClassHashtable.h"

namespace necko {
namespace {

using Clock = std::chrono::steady_clock;

bool IsIpLiteral(const std::string& host) {
  PRNetAddr addr{};
  return PR_StringToNetAddr(host.c_str(), &addr) == PR_SUCCESS;
}

std::string FormatNetAddr(const mozilla::net::NetAddr& addr) {
  char buf[128]{};
  if (addr.ToStringBuffer(buf, sizeof(buf))) {
    return std::string(buf);
  }
  return {};
}

std::vector<std::string> SystemResolve(const std::string& host) {
  std::vector<std::string> out;
  PRAddrInfo* ai = PR_GetAddrInfoByName(
      host.c_str(), PR_AF_UNSPEC, PR_AI_ADDRCONFIG | PR_AI_NOCANONNAME);
  if (ai) {
    void* iter = nullptr;
    PRNetAddr addr{};
    while ((iter = PR_EnumerateAddrInfo(iter, ai, 0, &addr)) != nullptr) {
      char buf[128]{};
      if (PR_NetAddrToString(&addr, buf, sizeof(buf)) == PR_SUCCESS) {
        std::string ip(buf);
        if (std::find(out.begin(), out.end(), ip) == out.end()) {
          out.push_back(std::move(ip));
        }
      }
    }
    PR_FreeAddrInfo(ai);
  }
  if (out.empty()) {
    // Fallback without AI_ADDRCONFIG (handles loopback-only environments).
    struct addrinfo hints{};
    hints.ai_family = AF_UNSPEC;
    hints.ai_socktype = SOCK_STREAM;
    struct addrinfo* res = nullptr;
    if (::getaddrinfo(host.c_str(), nullptr, &hints, &res) == 0 && res) {
      for (auto* p = res; p; p = p->ai_next) {
        char buf[128]{};
        if (p->ai_family == AF_INET) {
          auto* sin = reinterpret_cast<struct sockaddr_in*>(p->ai_addr);
          if (::inet_ntop(AF_INET, &sin->sin_addr, buf, sizeof(buf))) {
            std::string ip(buf);
            if (std::find(out.begin(), out.end(), ip) == out.end())
              out.push_back(std::move(ip));
          }
        } else if (p->ai_family == AF_INET6) {
          auto* sin6 = reinterpret_cast<struct sockaddr_in6*>(p->ai_addr);
          if (::inet_ntop(AF_INET6, &sin6->sin6_addr, buf, sizeof(buf))) {
            std::string ip(buf);
            if (std::find(out.begin(), out.end(), ip) == out.end())
              out.push_back(std::move(ip));
          }
        }
      }
      ::freeaddrinfo(res);
    }
  }
  if (out.empty()) {
    throw std::runtime_error("system DNS lookup failed for " + host);
  }
  return out;
}

}  // namespace

struct Resolver::Impl {
  struct CacheEntry {
    ResolvedHost result;
    Clock::time_point expires;
  };
  DnsOverHttps config;
  DohTransport transport;
  std::unordered_map<std::string, CacheEntry> cache;

  // Query one DNS RR type using official mozilla::net::DNSPacket::EncodeRequest
  // and mozilla::net::DNSPacket::Decode (handles A, AAAA, CNAME, HTTPSSVC/SVCB).
  nsresult QueryDohType(const std::string& host, mozilla::net::TrrType type,
                        mozilla::net::DOHresp& resp,
                        mozilla::net::TypeRecordResultType& typeResult,
                        uint32_t& ttl, nsCString& cname, bool& transportError) {
    transportError = false;
    mozilla::net::DNSPacket pkt;
    nsCString wireQuery;
    nsresult rv = pkt.EncodeRequest(
        wireQuery, nsCString(host.data(), host.size()),
        static_cast<uint16_t>(type), /*aDisableECS=*/true);
    if (NS_FAILED(rv)) {
      return rv;
    }

    Response httpResp;
    try {
      httpResp = transport(std::string(wireQuery.data(), wireQuery.size()));
    } catch (...) {
      transportError = true;
      throw;
    }
    if (httpResp.status != 200 || httpResp.body.empty()) {
      transportError = (httpResp.status >= 500 || httpResp.status == 0);
      return NS_ERROR_FAILURE;
    }

    rv = pkt.FillBuffer([&](unsigned char buf[mozilla::net::DNSPacket::MAX_SIZE]) -> int {
      if (httpResp.body.size() > mozilla::net::DNSPacket::MAX_SIZE) {
        return -1;
      }
      std::memcpy(buf, httpResp.body.data(), httpResp.body.size());
      return static_cast<int>(httpResp.body.size());
    });
    if (NS_FAILED(rv)) {
      return rv;
    }

    nsCString hostCopy(host.data(), host.size());
    pkt.SetOriginHost(mozilla::Some(hostCopy));
    nsClassHashtable<nsCStringHashKey, mozilla::net::DOHresp> additional;
    return pkt.Decode(hostCopy, type, cname, /*aAllowRFC1918=*/true, resp,
                      typeResult, additional, ttl);
  }
};

Resolver::Resolver(DnsOverHttps config, DohTransport transport)
    : impl(std::make_unique<Impl>()) {
  impl->config = std::move(config);
  impl->transport = std::move(transport);
}

Resolver::~Resolver() = default;

void Resolver::ClearCache() { impl->cache.clear(); }

ResolvedHost Resolver::Resolve(const std::string& host, uint16_t port) {
  if (IsIpLiteral(host)) {
    return {{host}, {}, {}};
  }
  if (impl->config.resolver.host.empty() || !impl->transport) {
    return {SystemResolve(host), {}, {}};
  }

  std::string key = host + ":" + std::to_string(port);
  auto now = Clock::now();
  if (auto it = impl->cache.find(key); it != impl->cache.end()) {
    if (it->second.expires > now) {
      return it->second.result;
    }
    impl->cache.erase(it);
  }

  ResolvedHost resolved;
  uint32_t minTtl = 300;
  bool anyTtl = false;
  bool anySuccess = false;
  bool hadTransportError = false;
  std::string lastTransportErr;

  auto recordTtl = [&](uint32_t t) {
    if (t > 0) {
      minTtl = anyTtl ? std::min(minTtl, t) : t;
      anyTtl = true;
    }
  };

  auto appendAddrs = [&](const mozilla::net::DOHresp& resp) {
    for (const auto& na : resp.mAddresses) {
      std::string ip = FormatNetAddr(na);
      if (!ip.empty() &&
          std::find(resolved.addresses.begin(), resolved.addresses.end(), ip) ==
              resolved.addresses.end()) {
        resolved.addresses.push_back(std::move(ip));
      }
    }
  };

  // Query A and AAAA via official DNSPacket::EncodeRequest / Decode.
  for (auto rrType : {mozilla::net::TRRTYPE_A, mozilla::net::TRRTYPE_AAAA}) {
    mozilla::net::DOHresp resp;
    mozilla::net::TypeRecordResultType typeRes{mozilla::AsVariant(mozilla::Nothing())};
    uint32_t ttl = 0;
    nsCString cname;
    bool terr = false;
    try {
      nsresult rv = impl->QueryDohType(host, rrType, resp, typeRes, ttl, cname, terr);
      if (NS_SUCCEEDED(rv)) {
        anySuccess = true;
        appendAddrs(resp);
        recordTtl(ttl ? ttl : resp.mTtl);
      } else if (terr) {
        hadTransportError = true;
      }
    } catch (const std::exception& e) {
      hadTransportError = true;
      lastTransportErr = e.what();
    }
  }

  // Query HTTPS RR (type 65) via official DNSPacket::ParseHTTPS / HTTPSSVC
  // for ECHConfig, ALPN, and IP hints.
  if (anySuccess) {
    std::string qname =
        (port != 443) ? ("_" + std::to_string(port) + "._https." + host) : host;
    mozilla::net::DOHresp resp;
    mozilla::net::TypeRecordResultType typeRes{mozilla::AsVariant(mozilla::Nothing())};
    uint32_t ttl = 0;
    nsCString cname;
    bool terr = false;
    try {
      nsresult rv = impl->QueryDohType(qname, mozilla::net::TRRTYPE_HTTPSSVC,
                                       resp, typeRes, ttl, cname, terr);
      if (NS_SUCCEEDED(rv) &&
          typeRes.is<nsTArray<mozilla::net::SVCB>>()) {
        const auto& records = typeRes.as<nsTArray<mozilla::net::SVCB>>();
        // Pick lowest non-zero SvcPriority (ServiceMode per RFC 9460).
        const mozilla::net::SVCB* best = nullptr;
        for (const auto& rec : records) {
          if (rec.mSvcFieldPriority == 0) continue;
          if (!best || rec.mSvcFieldPriority < best->mSvcFieldPriority) {
            best = &rec;
          }
        }
        if (best) {
          for (const auto& param : best->mSvcFieldValue) {
            if (param.mValue.is<mozilla::net::SvcParamEchConfig>()) {
              const auto& ech =
                  param.mValue.as<mozilla::net::SvcParamEchConfig>().mValue;
              if (!ech.IsEmpty()) {
                resolved.echConfig.assign(ech.Data(), ech.Length());
              }
            } else if (param.mValue.is<mozilla::net::SvcParamAlpn>()) {
              for (const auto& proto :
                   param.mValue.as<mozilla::net::SvcParamAlpn>().mValue) {
                resolved.alpn.emplace_back(proto.Data(), proto.Length());
              }
            }
          }
        }
      }
    } catch (...) {
      // HTTPS RR is optional enhancement; ignore transport errors here.
    }
  }

  if (resolved.addresses.empty()) {
    if (hadTransportError && impl->config.systemOnTransportFailure) {
      return {SystemResolve(host), {}, {}};
    }
    if (hadTransportError && !lastTransportErr.empty()) {
      throw std::runtime_error("DoH transport failed: " + lastTransportErr);
    }
    throw std::runtime_error("DoH lookup returned no addresses for " + host);
  }

  if (anyTtl && minTtl > 0) {
    impl->cache[key] = {resolved, now + std::chrono::seconds(minTtl)};
  }
  return resolved;
}

}  // namespace necko
