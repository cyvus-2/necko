#include "necko_client.h"

#include <algorithm>
#include <cctype>
#include <ctime>
#include <list>
#include <memory>
#include <numeric>
#include <set>
#include <stdexcept>
#include <unordered_map>
#include <vector>

#include "CacheControlParser.h"
#include "Preload.h"
#include "Resolver.h"
#include "nsHttp.h"
#include "nsHttpChunkedDecoder.h"
#include "nsHttpRequestHead.h"
#include "nsHttpResponseHead.h"
#include "nsIHttpHeaderVisitor.h"

namespace necko {
namespace {

using namespace mozilla::net;

std::string ToLowerAscii(std::string_view sv) {
  std::string out;
  out.reserve(sv.size());
  for (unsigned char c : sv) {
    out.push_back(static_cast<char>(std::tolower(c)));
  }
  return out;
}

std::string TrimAscii(std::string_view sv) {
  size_t a = 0;
  while (a < sv.size() && std::isspace(static_cast<unsigned char>(sv[a]))) ++a;
  size_t b = sv.size();
  while (b > a && std::isspace(static_cast<unsigned char>(sv[b - 1]))) --b;
  return std::string(sv.substr(a, b - a));
}

std::string FormatAuthority(const Origin& o) {
  std::string host =
      o.host.find(':') == std::string::npos ? o.host : "[" + o.host + "]";
  if (o.port != 443) {
    host += ":" + std::to_string(o.port);
  }
  return host;
}

std::string OriginKey(const Origin& o) {
  return ToLowerAscii(o.host) + ":" + std::to_string(o.port);
}

Headers ParseHeadersFromBlock(std::string_view block) {
  Headers out;
  size_t pos = 0;
  while (pos < block.size()) {
    size_t eol = block.find("\r\n", pos);
    if (eol == std::string_view::npos) eol = block.size();
    std::string_view line = block.substr(pos, eol - pos);
    pos = (eol + 2 <= block.size()) ? (eol + 2) : block.size();
    auto colon = line.find(':');
    if (colon == std::string_view::npos) continue;
    out.emplace_back(TrimAscii(line.substr(0, colon)),
                     TrimAscii(line.substr(colon + 1)));
  }
  return out;
}

std::string FindHeader(const Headers& hdrs, std::string_view lowerName) {
  for (const auto& [k, v] : hdrs) {
    if (ToLowerAscii(k) == lowerName) return v;
  }
  return {};
}

// Build an official nsHttpResponseHead from status + Headers so official
// ComputeCurrentAge / ComputeFreshnessLifetime / MustValidate / NoStore /
// UpdateHeaders drive all HTTP cache decisions.
std::unique_ptr<nsHttpResponseHead> BuildOfficialResponseHead(
    unsigned status, const Headers& hdrs) {
  auto head = std::make_unique<nsHttpResponseHead>();
  nsCString statusLine;
  statusLine.AppendPrintf("HTTP/1.1 %u OK", status);
  head->ParseStatusLine(statusLine);
  for (const auto& [k, v] : hdrs) {
    nsCString line;
    line.Append(k.data(), k.size());
    line.AppendLiteral(": ");
    line.Append(v.data(), v.size());
    head->ParseHeaderLine(line);
  }
  return head;
}

Headers ExtractHeaders(const nsHttpResponseHead& head) {
  Headers out;
  struct Visitor final : public nsIHttpHeaderVisitor {
    NS_INLINE_DECL_THREADSAFE_REFCOUNTING(Visitor)
    nsresult QueryInterface(REFNSIID, void**) override {
      return NS_NOINTERFACE;
    }
    Headers& dst;
    explicit Visitor(Headers& d) : dst(d) {}
    nsresult VisitHeader(const nsACString& name,
                         const nsACString& value) override {
      dst.emplace_back(std::string(name.Data(), name.Length()),
                       std::string(value.Data(), value.Length()));
      return NS_OK;
    }
   private:
    ~Visitor() = default;
  };
  RefPtr<Visitor> visitor = new Visitor(out);
  const_cast<nsHttpResponseHead&>(head).VisitHeaders(
      visitor, nsHttpHeaderArray::eFilterResponse);
  return out;
}

bool VaryMatches(const Headers& cachedRespHeaders,
                 const Headers& cachedReqHeaders, const Headers& reqHeaders) {
  std::string vary = FindHeader(cachedRespHeaders, "vary");
  if (vary.empty()) return true;
  size_t pos = 0;
  while (pos < vary.size()) {
    size_t comma = vary.find(',', pos);
    if (comma == std::string::npos) comma = vary.size();
    std::string name =
        ToLowerAscii(TrimAscii(std::string_view(vary).substr(pos, comma - pos)));
    pos = comma + 1;
    if (name.empty()) continue;
    if (name == "*") return false;
    if (FindHeader(cachedReqHeaders, name) != FindHeader(reqHeaders, name)) {
      return false;
    }
  }
  return true;
}

bool IsCacheableStatus(unsigned status) {
  switch (status) {
    case 200:
    case 203:
    case 204:
    case 206:
    case 300:
    case 301:
    case 404:
    case 405:
    case 410:
    case 414:
    case 501:
      return true;
    default:
      return false;
  }
}

uint32_t NowSeconds() {
  return static_cast<uint32_t>(std::time(nullptr));
}

bool IsRedirectStatus(unsigned status) {
  return status == 301 || status == 302 || status == 303 || status == 307 ||
         status == 308;
}

std::string ResolveRedirectSameOrigin(const Origin& origin,
                                      const std::string& basePath,
                                      const std::string& location) {
  std::string s = TrimAscii(location);
  if (s.empty()) return {};
  if (auto hash = s.find('#'); hash != std::string::npos) s.resize(hash);
  if (s.empty()) return {};
  std::string lower = ToLowerAscii(s);
  if (lower.rfind("https://", 0) == 0 || s.rfind("//", 0) == 0) {
    size_t start = lower.rfind("https://", 0) == 0 ? 8 : 2;
    size_t slash = s.find('/', start);
    std::string auth = (slash == std::string::npos)
                           ? s.substr(start)
                           : s.substr(start, slash - start);
    std::string host = auth;
    uint16_t port = 443;
    auto colon = auth.rfind(':');
    if (colon != std::string::npos && auth.find(']') == std::string::npos) {
      host = auth.substr(0, colon);
      try {
        port = static_cast<uint16_t>(std::stoi(auth.substr(colon + 1)));
      } catch (...) {
        return {};
      }
    }
    if (ToLowerAscii(host) != ToLowerAscii(origin.host) ||
        port != origin.port) {
      return {};
    }
    return (slash == std::string::npos) ? "/" : s.substr(slash);
  }
  if (s.find("://") != std::string::npos) return {};
  if (s.front() == '/') return s;
  std::string dir = basePath;
  if (auto q = dir.find('?'); q != std::string::npos) dir.resize(q);
  auto slash = dir.rfind('/');
  dir = (slash == std::string::npos) ? "/" : dir.substr(0, slash + 1);
  return dir + s;
}

// Execute a single HTTP/1.1 request over a TlsConnection using official
// nsHttpRequestHead::Flatten, nsHttpResponseHead::ParseStatusLine/ParseHeaderLine,
// and nsHttpChunkedDecoder::HandleChunkedContent.
Response ExecuteHttp1Request(TlsConnection& tls, std::string& leftover,
                             const Origin& origin, const char* method,
                             const std::string& path, const Headers& headers,
                             std::string_view body, bool& keepAliveOut) {
  nsHttp::CreateAtomTable();
  nsHttpRequestHead req;
  req.SetMethod(nsCString(method));
  req.SetVersion(HttpVersion::v1_1);
  req.SetHTTPS(true);
  std::string normPath = path.empty() ? "/" : path;
  req.SetRequestURI(nsCString(normPath.data(), normPath.size()));
  std::string auth = FormatAuthority(origin);
  req.SetHeader(nsHttp::Host, nsCString(auth.data(), auth.size()));
  req.SetHeader(nsHttp::Connection, "keep-alive"_ns);
  for (const auto& [k, v] : headers) {
    nsHttpAtom atom = nsHttp::ResolveAtom(nsCString(k.data(), k.size()));
    if (atom) req.SetHeader(atom, nsCString(v.data(), v.size()), true);
  }
  if (!body.empty()) {
    nsCString cl;
    cl.AppendInt(static_cast<uint64_t>(body.size()));
    req.SetHeader(nsHttp::Content_Length, cl);
  }

  nsCString flat;
  req.Flatten(flat, false);
  flat.AppendLiteral("\r\n");
  if (!body.empty()) {
    flat.Append(body.data(), body.size());
  }
  tls.WriteAll(std::string_view(flat.Data(), flat.Length()));

  std::string buf = std::move(leftover);
  leftover.clear();

  auto readMore = [&]() -> bool {
    std::string chunk = tls.Read();
    if (chunk.empty()) return false;
    buf.append(chunk);
    return true;
  };

  nsHttpResponseHead respHead;
  for (;;) {
    size_t hdrEnd = buf.find("\r\n\r\n");
    while (hdrEnd == std::string::npos) {
      if (!readMore()) {
        throw std::runtime_error("unexpected EOF reading HTTP/1.1 headers");
      }
      hdrEnd = buf.find("\r\n\r\n");
    }
    respHead.Reset();
    size_t pos = 0;
    bool first = true;
    while (pos < hdrEnd) {
      size_t eol = buf.find("\r\n", pos);
      if (eol == std::string::npos || eol > hdrEnd) eol = hdrEnd;
      nsCString line(buf.data() + pos, eol - pos);
      pos = eol + 2;
      if (first) {
        if (NS_FAILED(respHead.ParseStatusLine(line))) {
          throw std::runtime_error("invalid HTTP/1.1 status line");
        }
        first = false;
      } else {
        respHead.ParseHeaderLine(line);
      }
    }
    buf.erase(0, hdrEnd + 4);
    if (respHead.Status() >= 100 && respHead.Status() < 200) {
      continue;
    }
    break;
  }

  Response out;
  out.status = respHead.Status();
  out.headers = ExtractHeaders(respHead);
  out.source = Response::Network;

  bool isNoBody =
      (std::string_view(method) == "HEAD") || out.status == 204 ||
      out.status == 304 || (out.status >= 100 && out.status < 200);
  bool chunked = respHead.HasHeaderValue(nsHttp::Transfer_Encoding, "chunked");
  int64_t contentLength = respHead.ContentLength();
  keepAliveOut = !respHead.HasHeaderValue(nsHttp::Connection, "close");

  if (isNoBody) {
    leftover = std::move(buf);
    return out;
  }

  if (chunked) {
    nsHttpChunkedDecoder decoder;
    for (;;) {
      if (!buf.empty()) {
        uint32_t avail = static_cast<uint32_t>(buf.size());
        uint32_t decoded = 0;
        uint32_t remaining = 0;
        std::string tmp = buf;
        nsresult rv = decoder.HandleChunkedContent(tmp.data(), avail, &decoded,
                                                   &remaining);
        if (NS_FAILED(rv)) {
          throw std::runtime_error("official nsHttpChunkedDecoder failed");
        }
        out.body.append(tmp.data(), decoded);
        if (decoder.ReachedEOF()) {
          if (remaining > 0 && remaining <= avail) {
            leftover.assign(tmp.data() + avail - remaining, remaining);
          }
          break;
        }
        buf.clear();
      }
      if (!readMore()) {
        throw std::runtime_error("unexpected EOF in HTTP/1.1 chunked body");
      }
    }
  } else if (contentLength >= 0) {
    size_t target = static_cast<size_t>(contentLength);
    while (buf.size() < target) {
      if (!readMore()) {
        throw std::runtime_error("unexpected EOF in HTTP/1.1 body");
      }
    }
    out.body.assign(buf.data(), target);
    leftover.assign(buf.data() + target, buf.size() - target);
  } else {
    keepAliveOut = false;
    while (readMore()) {
    }
    out.body = std::move(buf);
  }

  return out;
}

}  // namespace

struct Client::Impl {
  TrustStore trust;
  ClientOptions opts;
  std::unique_ptr<Resolver> resolver;

  struct PooledConn {
    std::unique_ptr<TlsConnection> tls;
    std::unique_ptr<Session> h2;
    std::string h1Leftover;
    bool isH2 = false;
    bool reusable = true;
  };

  std::unordered_map<std::string, PooledConn> pool;
  std::list<std::string> poolLru;

  struct CacheEntry {
    std::string key;
    Response response;
    Headers requestHeaders;
    std::unique_ptr<nsHttpResponseHead> officialHead;
    uint32_t storedAt = 0;
    size_t bytes = 0;
  };
  std::unordered_map<std::string, std::list<CacheEntry>::iterator> cacheIndex;
  std::list<CacheEntry> cacheLru;
  size_t cacheUsedBytes = 0;

  Impl(const TrustStore& t, ClientOptions o) : trust(t), opts(std::move(o)) {
    resolver = std::make_unique<Resolver>(
        opts.doh, [this](const std::string& wireQuery) -> Response {
          return ExecuteDohPost(wireQuery);
        });
  }

  Response ExecuteDohPost(const std::string& wireQuery) {
    std::vector<std::string> addrs;
    if (!opts.doh.bootstrapAddress.empty()) {
      addrs.push_back(opts.doh.bootstrapAddress);
    }
    TlsConnection tls(trust, opts.doh.resolver.host, opts.doh.resolver.port,
                      addrs);
    Headers hdrs = {
        {"content-type", "application/dns-message"},
        {"accept", "application/dns-message"},
        {"content-length", std::to_string(wireQuery.size())},
    };
    if (tls.NegotiatedAlpn() == "h2") {
      Session sess;
      std::string auth = FormatAuthority(opts.doh.resolver);
      uint32_t sid = sess.Post(auth, opts.doh.path, hdrs);
      size_t off = 0;
      Response resp;
      bool done = false;
      while (!done) {
        while (off < wireQuery.size()) {
          size_t n = sess.Write(
              sid, std::string_view(wireQuery).substr(off), true);
          if (n == 0) break;
          off += n;
        }
        if (wireQuery.empty()) {
          sess.Write(sid, {}, true);
        }
        auto out = sess.TakeOutput();
        if (!out.empty()) tls.WriteAll(out);
        auto in = tls.Read();
        if (in.empty()) break;
        sess.Feed(in);
        for (auto& ev : sess.TakeEvents()) {
          if (ev.stream != sid) continue;
          if (ev.kind == Event::HeadersReceived && ev.code >= 200) {
            resp.status = ev.code;
            resp.headers = ParseHeadersFromBlock(ev.bytes);
          } else if (ev.kind == Event::Data) {
            resp.body.append(ev.bytes);
          } else if (ev.kind == Event::End || ev.kind == Event::Reset) {
            done = true;
          }
        }
      }
      return resp;
    }
    std::string leftover;
    bool ka = false;
    return ExecuteHttp1Request(tls, leftover, opts.doh.resolver, "POST",
                               opts.doh.path, hdrs, wireQuery, ka);
  }

  void TouchPoolLru(const std::string& key) {
    poolLru.remove(key);
    poolLru.push_front(key);
    while (pool.size() > opts.maxOrigins && !poolLru.empty()) {
      std::string victim = poolLru.back();
      poolLru.pop_back();
      if (victim != key) {
        pool.erase(victim);
      }
    }
  }

  PooledConn& AcquireConnection(const Origin& origin) {
    std::string key = OriginKey(origin);
    auto it = pool.find(key);
    if (it != pool.end() && it->second.reusable &&
        (!it->second.isH2 || (it->second.h2 && it->second.h2->CanReuse()))) {
      TouchPoolLru(key);
      return it->second;
    }
    pool.erase(key);

    ResolvedHost resolved = resolver->Resolve(origin.host, origin.port);
    std::unique_ptr<TlsConnection> tls;
    if (!resolved.echConfig.empty()) {
      try {
        tls = std::make_unique<TlsConnection>(
            trust, origin.host, origin.port, resolved.addresses,
            resolved.echConfig);
      } catch (...) {
        // Fallback without ECH if server does not match stale HTTPS RR ECH.
        tls = std::make_unique<TlsConnection>(trust, origin.host, origin.port,
                                              resolved.addresses);
      }
    } else {
      tls = std::make_unique<TlsConnection>(trust, origin.host, origin.port,
                                            resolved.addresses);
    }

    PooledConn pc;
    pc.isH2 = (tls->NegotiatedAlpn() == "h2");
    pc.tls = std::move(tls);
    if (pc.isH2) {
      pc.h2 = std::make_unique<Session>();
    }
    pc.reusable = true;
    auto [inserted, _] = pool.emplace(key, std::move(pc));
    TouchPoolLru(key);
    return inserted->second;
  }

  void EvictCacheToBudget() {
    while (cacheUsedBytes > opts.cacheBytes && !cacheLru.empty()) {
      auto& back = cacheLru.back();
      cacheUsedBytes -= back.bytes;
      cacheIndex.erase(back.key);
      cacheLru.pop_back();
    }
  }

  void StoreCache(const std::string& cacheKey, const Headers& reqHeaders,
                  const Response& resp) {
    if (opts.cacheBytes == 0 || !IsCacheableStatus(resp.status)) return;
    auto head = BuildOfficialResponseHead(resp.status, resp.headers);
    if (head->NoStore()) return;
    if (FindHeader(resp.headers, "vary") == "*") return;

    size_t entryBytes = resp.body.size() + 256;
    if (entryBytes > opts.cacheBytes) return;

    if (auto it = cacheIndex.find(cacheKey); it != cacheIndex.end()) {
      cacheUsedBytes -= it->second->bytes;
      cacheLru.erase(it->second);
      cacheIndex.erase(it);
    }

    CacheEntry entry;
    entry.key = cacheKey;
    entry.response = resp;
    entry.requestHeaders = reqHeaders;
    entry.officialHead = std::move(head);
    entry.storedAt = NowSeconds();
    entry.bytes = entryBytes;

    cacheLru.push_front(std::move(entry));
    cacheIndex[cacheKey] = cacheLru.begin();
    cacheUsedBytes += entryBytes;
    EvictCacheToBudget();
  }

  enum class CacheState { Miss, Fresh, NeedsRevalidation };
  CacheState LookupCache(const std::string& cacheKey, const Resource& res,
                         CacheEntry*& outEntry) {
    outEntry = nullptr;
    auto it = cacheIndex.find(cacheKey);
    if (it == cacheIndex.end()) return CacheState::Miss;
    CacheEntry& e = *it->second;
    if (!VaryMatches(e.response.headers, e.requestHeaders, res.headers)) {
      return CacheState::Miss;
    }

    // Check request Cache-Control using official CacheControlParser.
    std::string reqCC = FindHeader(res.headers, "cache-control");
    if (!reqCC.empty()) {
      CacheControlParser reqCcParser(nsCString(reqCC.data(), reqCC.size()));
      if (reqCcParser.NoStore() || reqCcParser.NoCache()) {
        outEntry = &e;
        return CacheState::NeedsRevalidation;
      }
    }

    // Use official nsHttpResponseHead cache freshness computation!
    uint32_t now = NowSeconds();
    uint32_t age = 0;
    uint32_t lifetime = 0;
    nsresult rvAge = e.officialHead->ComputeCurrentAge(now, e.storedAt, &age);
    nsresult rvLife = e.officialHead->ComputeFreshnessLifetime(&lifetime);
    bool mustVal = e.officialHead->MustValidate();
    if (!mustVal && NS_SUCCEEDED(rvAge) && NS_SUCCEEDED(rvLife) &&
        lifetime > 0 && age < lifetime) {
      cacheLru.splice(cacheLru.begin(), cacheLru, it->second);
      outEntry = &e;
      return CacheState::Fresh;
    }

    // Check if we have ETag or Last-Modified for conditional 304 revalidation.
    bool hasValidators =
        !FindHeader(e.response.headers, "etag").empty() ||
        !FindHeader(e.response.headers, "last-modified").empty();
    if (hasValidators) {
      outEntry = &e;
      return CacheState::NeedsRevalidation;
    }
    return CacheState::Miss;
  }

  std::vector<Response> FetchNetworkBatch(
      const Origin& origin, const std::vector<Resource>& resources,
      const std::vector<size_t>& indices,
      std::unordered_map<size_t, CacheEntry*>& revalidators) {
    std::vector<Response> results(indices.size());
    if (indices.empty()) return results;

    std::string auth = FormatAuthority(origin);
    PooledConn& pc = AcquireConnection(origin);

    if (!pc.isH2) {
      // HTTP/1.1 sequential execution over official nsHttpRequestHead +
      // nsHttpResponseHead + nsHttpChunkedDecoder.
      for (size_t pos = 0; pos < indices.size(); ++pos) {
        const Resource& res = resources[indices[pos]];
        Headers hdrs = res.headers;
        auto rit = revalidators.find(indices[pos]);
        if (rit != revalidators.end() && rit->second) {
          std::string etag = FindHeader(rit->second->response.headers, "etag");
          std::string lm =
              FindHeader(rit->second->response.headers, "last-modified");
          if (!etag.empty()) hdrs.emplace_back("If-None-Match", etag);
          if (!lm.empty()) hdrs.emplace_back("If-Modified-Since", lm);
        }
        bool ka = false;
        PooledConn& cur = AcquireConnection(origin);
        Response r = ExecuteHttp1Request(*cur.tls, cur.h1Leftover, origin, "GET",
                                         res.path, hdrs, {}, ka);
        cur.reusable = ka;
        if (r.status == 304 && rit != revalidators.end() && rit->second) {
          auto delta = BuildOfficialResponseHead(304, r.headers);
          rit->second->officialHead->UpdateHeaders(delta.get());
          rit->second->storedAt = NowSeconds();
          rit->second->response.headers =
              ExtractHeaders(*rit->second->officialHead);
          Response merged = rit->second->response;
          merged.source = Response::Revalidated;
          results[pos] = std::move(merged);
        } else {
          results[pos] = std::move(r);
        }
      }
      return results;
    }

    // HTTP/2 multiplexed execution over official Http2Session!
    struct PendingItem {
      size_t batchPos;
      size_t origIdx;
      uint32_t streamId = 0;
      Response resp;
      bool done = false;
      bool reset = false;
    };

    std::vector<PendingItem> items;
    items.reserve(indices.size());
    for (size_t pos = 0; pos < indices.size(); ++pos) {
      items.push_back({pos, indices[pos]});
    }

    size_t nextToLaunch = 0;
    size_t completed = 0;
    size_t totalBodyBytes = 0;
    std::unordered_map<uint32_t, size_t> streamToItem;

    auto launchAvailable = [&](PooledConn& conn) {
      size_t limit = std::max<size_t>(1, opts.concurrentStreams);
      size_t avail = conn.h2->AvailableStreams();
      if (avail > 0) limit = std::min(limit, avail + streamToItem.size());
      while (nextToLaunch < items.size() && streamToItem.size() < limit &&
             conn.h2->CanReuse()) {
        auto& item = items[nextToLaunch];
        const Resource& res = resources[item.origIdx];
        Headers hdrs = res.headers;
        auto rit = revalidators.find(item.origIdx);
        if (rit != revalidators.end() && rit->second) {
          std::string etag = FindHeader(rit->second->response.headers, "etag");
          std::string lm =
              FindHeader(rit->second->response.headers, "last-modified");
          if (!etag.empty()) hdrs.emplace_back("If-None-Match", etag);
          if (!lm.empty()) hdrs.emplace_back("If-Modified-Since", lm);
        }
        item.streamId = conn.h2->Get(auth, res.path, hdrs);
        streamToItem[item.streamId] = nextToLaunch;
        ++nextToLaunch;
      }
    };

    while (completed < items.size()) {
      PooledConn& conn = AcquireConnection(origin);
      launchAvailable(conn);
      if (streamToItem.empty()) {
        throw std::runtime_error("unable to launch HTTP/2 streams");
      }

      bool needReconnect = false;
      while (!streamToItem.empty()) {
        launchAvailable(conn);
        auto out = conn.h2->TakeOutput();
        if (!out.empty()) {
          conn.tls->WriteAll(out);
        }
        auto in = conn.tls->Read();
        if (in.empty()) {
          conn.reusable = false;
          needReconnect = true;
          break;
        }
        conn.h2->Feed(in);
        for (auto& ev : conn.h2->TakeEvents()) {
          if (ev.kind == Event::GoAway) {
            conn.reusable = false;
            continue;
          }
          auto sit = streamToItem.find(ev.stream);
          if (sit == streamToItem.end()) continue;
          auto& item = items[sit->second];
          if (ev.kind == Event::HeadersReceived) {
            if (ev.code >= 200) {
              item.resp.status = ev.code;
              item.resp.headers = ParseHeadersFromBlock(ev.bytes);
            }
          } else if (ev.kind == Event::Data) {
            totalBodyBytes += ev.bytes.size();
            if (opts.maxBatchBytes > 0 && totalBodyBytes > opts.maxBatchBytes) {
              throw std::runtime_error("batch response exceeded maxBatchBytes");
            }
            item.resp.body.append(ev.bytes);
          } else if (ev.kind == Event::End) {
            item.done = true;
            auto rit = revalidators.find(item.origIdx);
            if (item.resp.status == 304 && rit != revalidators.end() &&
                rit->second) {
              auto delta = BuildOfficialResponseHead(304, item.resp.headers);
              rit->second->officialHead->UpdateHeaders(delta.get());
              rit->second->storedAt = NowSeconds();
              rit->second->response.headers =
                  ExtractHeaders(*rit->second->officialHead);
              Response merged = rit->second->response;
              merged.source = Response::Revalidated;
              results[item.batchPos] = std::move(merged);
            } else {
              item.resp.source = Response::Network;
              results[item.batchPos] = std::move(item.resp);
            }
            streamToItem.erase(sit);
            ++completed;
          } else if (ev.kind == Event::Reset) {
            item.reset = true;
            streamToItem.erase(sit);
            throw std::runtime_error("HTTP/2 stream reset by peer");
          }
        }
        if (!conn.h2->CanReuse() && streamToItem.empty()) {
          conn.reusable = false;
          break;
        }
      }

      if (needReconnect && completed < items.size()) {
        // Retry unprocessed streams on a fresh connection.
        pool.erase(OriginKey(origin));
        streamToItem.clear();
        // Reset nextToLaunch to first incomplete item.
        nextToLaunch = 0;
        while (nextToLaunch < items.size() && items[nextToLaunch].done) {
          ++nextToLaunch;
        }
      }
    }

    return results;
  }
};

Client::Client(const TrustStore& trust, ClientOptions opts)
    : impl(std::make_unique<Impl>(trust, std::move(opts))) {}

Client::~Client() = default;

void Client::ClearCache() {
  impl->cacheIndex.clear();
  impl->cacheLru.clear();
  impl->cacheUsedBytes = 0;
  impl->resolver->ClearCache();
}

std::vector<Response> Client::Fetch(const Origin& origin,
                                    const std::vector<Resource>& resources) {
  std::vector<Response> out(resources.size());
  if (resources.empty()) return out;

  // Order network fetches by priority (smaller first, blocking first).
  std::vector<size_t> order(resources.size());
  std::iota(order.begin(), order.end(), 0);
  std::stable_sort(order.begin(), order.end(), [&](size_t a, size_t b) {
    if (resources[a].priority != resources[b].priority) {
      return resources[a].priority < resources[b].priority;
    }
    return resources[a].blocking && !resources[b].blocking;
  });

  std::vector<size_t> netIndices;
  std::unordered_map<size_t, Impl::CacheEntry*> revalidators;

  for (size_t idx : order) {
    std::string cacheKey = OriginKey(origin) + " " + resources[idx].path;
    Impl::CacheEntry* entry = nullptr;
    auto st = impl->LookupCache(cacheKey, resources[idx], entry);
    if (st == Impl::CacheState::Fresh && entry) {
      Response hit = entry->response;
      hit.source = Response::FreshCache;
      out[idx] = std::move(hit);
    } else {
      if (st == Impl::CacheState::NeedsRevalidation && entry) {
        revalidators[idx] = entry;
      }
      netIndices.push_back(idx);
    }
  }

  if (!netIndices.empty()) {
    auto fetched =
        impl->FetchNetworkBatch(origin, resources, netIndices, revalidators);
    for (size_t i = 0; i < netIndices.size(); ++i) {
      size_t idx = netIndices[i];
      out[idx] = std::move(fetched[i]);
      if (out[idx].source == Response::Network) {
        std::string cacheKey = OriginKey(origin) + " " + resources[idx].path;
        impl->StoreCache(cacheKey, resources[idx].headers, out[idx]);
      }
    }
  }

  return out;
}

Response Client::Get(const Origin& origin, const Resource& resource) {
  auto v = Fetch(origin, {resource});
  return std::move(v.front());
}

PageResources Client::Load(const Origin& origin, const Resource& resource,
                           size_t maxPreloads) {
  PageResources page;
  Resource current = resource;
  std::set<std::string> visited;

  for (int hops = 0; hops <= 10; ++hops) {
    visited.insert(current.path);
    Response resp = Get(origin, current);
    if (IsRedirectStatus(resp.status)) {
      std::string loc = FindHeader(resp.headers, "location");
      std::string nextPath =
          ResolveRedirectSameOrigin(origin, current.path, loc);
      if (nextPath.empty()) {
        page.document = std::move(resp);
        page.finalPath = current.path;
        return page;
      }
      if (visited.count(nextPath) || hops == 10) {
        throw std::runtime_error("redirect loop or limit exceeded");
      }
      current.path = std::move(nextPath);
      continue;
    }
    page.finalPath = current.path;
    auto preloadResources =
        SelectPreloads(origin, page.finalPath, resp.headers, maxPreloads);
    page.document = std::move(resp);
    if (!preloadResources.empty()) {
      auto preloadResps = Fetch(origin, preloadResources);
      page.preloads.reserve(preloadResources.size());
      for (size_t i = 0; i < preloadResources.size(); ++i) {
        page.preloads.emplace_back(preloadResources[i].path,
                                   std::move(preloadResps[i]));
      }
    }
    return page;
  }
  throw std::runtime_error("redirect limit exceeded");
}

}  // namespace necko
