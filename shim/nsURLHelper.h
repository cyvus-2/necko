#pragma once
#include <cstdint>
#include <cstring>
#include "nsString.h"

namespace mozilla::net {
inline void net_ParseContentType(const nsACString& aHeaderStr,
                                 nsACString& aContentType,
                                 nsACString& aContentCharset,
                                 bool* aHadCharset,
                                 int32_t* aCharsetStart = nullptr,
                                 int32_t* aCharsetEnd = nullptr) {
  if (aHadCharset) *aHadCharset = false;
  auto semi = aHeaderStr.FindChar(';');
  aContentType = semi == kNotFound ? aHeaderStr : Substring(aHeaderStr, 0, semi);
  aContentType.Trim(" \t");
  ToLowerCase(aContentType);
  if (semi != kNotFound) {
    nsCString rest = Substring(aHeaderStr, semi + 1);
    auto idx = rest.Find("charset=");
    if (idx != kNotFound) {
      nsCString cs = Substring(rest, idx + 8);
      auto e = cs.FindChar(';');
      if (e != kNotFound) cs.Truncate(e);
      cs.Trim(" \t\"'");
      aContentCharset = cs;
      if (aHadCharset) *aHadCharset = !cs.IsEmpty();
    }
  }
}
inline bool net_IsValidHTTPToken(const nsACString& aToken) {
  if (aToken.IsEmpty()) return false;
  for (unsigned char c : aToken) {
    if (!((c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') ||
          (c >= '0' && c <= '9') || std::strchr("!#$%&'*+-.^_`|~", c))) {
      return false;
    }
  }
  return true;
}
inline bool net_IsValidIPv4Addr(const nsACString&) { return false; }
inline bool net_IsValidIPv6Addr(const nsACString&) { return false; }
inline char* net_FindCharNotInSet(const char* aIter, const char* aStop,
                                  const char* aSet) {
  while (aIter != aStop && std::strchr(aSet, *aIter) != nullptr) ++aIter;
  return const_cast<char*>(aIter);
}
inline char* net_FindCharInSet(const char* aIter, const char* aStop,
                               const char* aSet) {
  while (aIter != aStop && std::strchr(aSet, *aIter) == nullptr) ++aIter;
  return const_cast<char*>(aIter);
}
inline char* net_RFindCharNotInSet(const char* aStart, const char* aEnd,
                                   const char* aSet) {
  const char* p = aEnd;
  while (p > aStart) {
    --p;
    if (std::strchr(aSet, *p) == nullptr) {
      return const_cast<char*>(p);
    }
  }
  return const_cast<char*>(aStart - 1);
}
inline void net_GetDefaultStatusTextForCode(uint16_t aStatus, nsACString& aOut) {
  switch (aStatus) {
    case 200: aOut.AssignLiteral("OK"); break;
    case 204: aOut.AssignLiteral("No Content"); break;
    case 206: aOut.AssignLiteral("Partial Content"); break;
    case 301: aOut.AssignLiteral("Moved Permanently"); break;
    case 302: aOut.AssignLiteral("Found"); break;
    case 304: aOut.AssignLiteral("Not Modified"); break;
    case 307: aOut.AssignLiteral("Temporary Redirect"); break;
    case 308: aOut.AssignLiteral("Permanent Redirect"); break;
    case 400: aOut.AssignLiteral("Bad Request"); break;
    case 403: aOut.AssignLiteral("Forbidden"); break;
    case 404: aOut.AssignLiteral("Not Found"); break;
    case 500: aOut.AssignLiteral("Internal Server Error"); break;
    default: aOut.AssignLiteral("HTTP"); break;
  }
}
inline nsresult net_ExtractURLScheme(const nsACString& aUrl, nsACString& aScheme) {
  auto pos = aUrl.FindChar(':');
  if (pos == kNotFound || pos == 0) return NS_ERROR_MALFORMED_URI;
  aScheme = Substring(aUrl, 0, static_cast<size_t>(pos));
  ToLowerCase(aScheme);
  return NS_OK;
}
}  // namespace mozilla::net
using mozilla::net::net_ExtractURLScheme;
using mozilla::net::net_ParseContentType;
using mozilla::net::net_IsValidHTTPToken;
using mozilla::net::net_FindCharNotInSet;
using mozilla::net::net_FindCharInSet;
using mozilla::net::net_RFindCharNotInSet;
using mozilla::net::net_GetDefaultStatusTextForCode;
inline bool NS_IsHTTPWhitespace(char c) {
  return c == ' ' || c == '\t' || c == '\r' || c == '\n';
}
