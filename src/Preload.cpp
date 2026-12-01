#include "Preload.h"

#include <algorithm>
#include <cctype>
#include <set>
#include <sstream>
#include <string_view>

#include "nsHttpHandler.h"
#include "nsIClassOfService.h"
#include "nsISupportsPriority.h"
#include "nsNetUtil.h"
#include "nsString.h"

namespace necko {
namespace {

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

bool HasRelPreload(std::string_view rel) {
  size_t i = 0;
  while (i < rel.size()) {
    while (i < rel.size() && std::isspace(static_cast<unsigned char>(rel[i]))) {
      ++i;
    }
    size_t start = i;
    while (i < rel.size() && !std::isspace(static_cast<unsigned char>(rel[i]))) {
      ++i;
    }
    if (ToLowerAscii(rel.substr(start, i - start)) == "preload") {
      return true;
    }
  }
  return false;
}

// Resolve a same-origin HTTPS href against basePath; returns empty string if
// cross-origin, non-HTTPS, or invalid.
std::string ResolveSameOriginPath(const Origin& origin,
                                  const std::string& basePath,
                                  std::string_view href) {
  std::string s = TrimAscii(href);
  if (s.empty()) return {};
  if (auto hash = s.find('#'); hash != std::string::npos) {
    s.resize(hash);
  }
  if (s.empty()) return {};

  std::string expectedAuth = origin.host;
  if (origin.port != 443) {
    expectedAuth += ":" + std::to_string(origin.port);
  }

  auto lower = ToLowerAscii(s);
  if (lower.rfind("https://", 0) == 0 || s.rfind("//", 0) == 0) {
    size_t start = lower.rfind("https://", 0) == 0 ? 8 : 2;
    size_t slash = s.find('/', start);
    std::string auth = (slash == std::string::npos)
                           ? s.substr(start)
                           : s.substr(start, slash - start);
    std::string authHost = auth;
    uint16_t authPort = 443;
    auto colon = auth.rfind(':');
    if (colon != std::string::npos && auth.find(']') == std::string::npos) {
      authHost = auth.substr(0, colon);
      try {
        authPort = static_cast<uint16_t>(std::stoi(auth.substr(colon + 1)));
      } catch (...) {
        return {};
      }
    }
    if (ToLowerAscii(authHost) != ToLowerAscii(origin.host) ||
        authPort != origin.port) {
      return {};
    }
    return (slash == std::string::npos) ? "/" : s.substr(slash);
  }
  if (s.find("://") != std::string::npos || s.rfind("data:", 0) == 0 ||
      s.rfind("javascript:", 0) == 0) {
    return {};
  }
  if (s.front() == '/') {
    return s;
  }
  // Relative path against basePath directory.
  std::string dir = basePath;
  if (auto q = dir.find('?'); q != std::string::npos) dir.resize(q);
  auto slash = dir.rfind('/');
  if (slash == std::string::npos) {
    dir = "/";
  } else {
    dir.resize(slash + 1);
  }
  return dir + s;
}

std::string CspDirectiveForAs(const std::string& asLower) {
  if (asLower == "script") return "script-src";
  if (asLower == "style") return "style-src";
  if (asLower == "image") return "img-src";
  if (asLower == "font") return "font-src";
  if (asLower == "fetch") return "connect-src";
  if (asLower == "audio" || asLower == "video" || asLower == "track") {
    return "media-src";
  }
  if (asLower == "object" || asLower == "embed") return "object-src";
  return {};
}

bool PolicyAllowsSameOrigin(const std::string& cspValue,
                            const std::string& directive,
                            const Origin& origin) {
  std::string matchedDirective;
  std::string defaultDirective;
  size_t pos = 0;
  while (pos < cspValue.size()) {
    size_t semi = cspValue.find(';', pos);
    if (semi == std::string::npos) semi = cspValue.size();
    std::string part = TrimAscii(std::string_view(cspValue).substr(pos, semi - pos));
    pos = semi + 1;
    if (part.empty()) continue;
    size_t sp = 0;
    while (sp < part.size() && !std::isspace(static_cast<unsigned char>(part[sp]))) {
      ++sp;
    }
    std::string name = ToLowerAscii(std::string_view(part).substr(0, sp));
    std::string rest = TrimAscii(std::string_view(part).substr(sp));
    if (name == directive && matchedDirective.empty()) {
      matchedDirective = rest;
    } else if (name == "default-src" && defaultDirective.empty()) {
      defaultDirective = rest;
    }
  }
  const std::string& active =
      !matchedDirective.empty() ? matchedDirective : defaultDirective;
  if (active.empty()) return true;

  std::string selfOrigin = "https://" + ToLowerAscii(origin.host);
  std::string selfWithPort =
      selfOrigin + (origin.port != 443 ? ":" + std::to_string(origin.port) : "");

  std::istringstream iss(active);
  std::string tok;
  while (iss >> tok) {
    std::string lt = ToLowerAscii(tok);
    if (lt == "'none'") return false;
    if (lt == "'self'" || lt == "*" || lt == "https:" || lt == selfOrigin ||
        lt == selfWithPort) {
      return true;
    }
  }
  return false;
}

bool AllowedByCsp(const Headers& responseHeaders, const std::string& asLower,
                  const Origin& origin) {
  std::string directive = CspDirectiveForAs(asLower);
  if (directive.empty()) return true;
  for (const auto& [k, v] : responseHeaders) {
    if (ToLowerAscii(k) == "content-security-policy") {
      if (!PolicyAllowsSameOrigin(v, directive, origin)) {
        return false;
      }
    }
  }
  return true;
}

int PriorityFromOfficialUrgency(const std::string& asLower,
                                const std::string& fetchPriorityLower) {
  uint32_t cosFlags = nsIClassOfService::Unblocked;
  if (asLower == "style") {
    cosFlags = nsIClassOfService::Leader;
  } else if (asLower == "script" || asLower == "font") {
    cosFlags = nsIClassOfService::Unblocked;
  } else if (asLower == "image") {
    cosFlags = nsIClassOfService::Follower;
  } else if (asLower == "fetch") {
    cosFlags = nsIClassOfService::Background;
  }
  int32_t supportsPrio = nsISupportsPriority::PRIORITY_NORMAL;
  if (fetchPriorityLower == "high") {
    supportsPrio = nsISupportsPriority::PRIORITY_HIGH;
  } else if (fetchPriorityLower == "low") {
    supportsPrio = nsISupportsPriority::PRIORITY_LOW;
  }
  return static_cast<int>(
      mozilla::net::nsHttpHandler::UrgencyFromCoSFlags(cosFlags, supportsPrio));
}

}  // namespace

std::vector<Resource> SelectPreloads(const Origin& origin,
                                     const std::string& basePath,
                                     const Headers& responseHeaders,
                                     size_t maxPreloads) {
  std::vector<Resource> out;
  if (maxPreloads == 0) return out;

  std::set<std::string> seen;
  for (const auto& [k, v] : responseHeaders) {
    if (ToLowerAscii(k) != "link") continue;

    // Parse RFC 8288 Link header using official Firefox 160.0.1
    // mozilla::net::ParseLinkHeader (verbatim from netwerk/base/nsNetUtil.cpp).
    nsString wideLink = NS_ConvertUTF8toUTF16(nsCString(v.data(), v.size()));
    nsTArray<mozilla::net::LinkHeader> parsed =
        mozilla::net::ParseLinkHeader(wideLink);

    for (const auto& lh : parsed) {
      if (out.size() >= maxPreloads) break;
      nsCString relUtf8 = NS_ConvertUTF16toUTF8(lh.mRel);
      if (!HasRelPreload(std::string_view(relUtf8.Data(), relUtf8.Length()))) {
        continue;
      }
      nsCString asUtf8 = NS_ConvertUTF16toUTF8(lh.mAs);
      std::string asLower =
          ToLowerAscii(TrimAscii(std::string_view(asUtf8.Data(), asUtf8.Length())));
      if (asLower.empty()) {
        // RFC 8288 / HTML Preload requires a valid `as` destination.
        continue;
      }
      static const std::set<std::string> kValidAs = {
          "audio", "document", "embed", "fetch", "font", "image",
          "object", "script", "style", "track", "video", "worker"};
      if (!kValidAs.count(asLower)) continue;

      if (!AllowedByCsp(responseHeaders, asLower, origin)) continue;

      nsCString hrefUtf8 = NS_ConvertUTF16toUTF8(lh.mHref);
      std::string resolvedPath = ResolveSameOriginPath(
          origin, basePath,
          std::string_view(hrefUtf8.Data(), hrefUtf8.Length()));
      if (resolvedPath.empty() || !seen.insert(resolvedPath).second) {
        continue;
      }

      nsCString fpUtf8 = NS_ConvertUTF16toUTF8(lh.mFetchPriority);
      std::string fpLower = ToLowerAscii(
          TrimAscii(std::string_view(fpUtf8.Data(), fpUtf8.Length())));

      Resource res;
      res.path = std::move(resolvedPath);
      res.priority = PriorityFromOfficialUrgency(asLower, fpLower);
      res.blocking = (asLower == "style" || asLower == "script");
      out.push_back(std::move(res));
    }
    if (out.size() >= maxPreloads) break;
  }

  std::stable_sort(out.begin(), out.end(),
                   [](const Resource& a, const Resource& b) {
                     return a.priority < b.priority;
                   });
  return out;
}

}  // namespace necko
