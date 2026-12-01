#pragma once
#include <cstdint>
#include "nsISupports.h"
class nsIRequest;
class nsIInputStream;

class nsIDNSService : public nsISupports {
 public:
  enum : uint32_t {
    RESOLVE_TYPE_DEFAULT = 0,
    RESOLVE_TYPE_TXT = 16,
    RESOLVE_TYPE_HTTPSSVC = 65,
    RESOLVE_BYPASS_CACHE = 1 << 0,
    RESOLVE_CANONICAL_NAME = 1 << 1,
    RESOLVE_PRIORITY_MEDIUM = 1 << 2,
    RESOLVE_PRIORITY_LOW = 1 << 3,
    RESOLVE_SPECULATE = 1 << 4,
    RESOLVE_DISABLE_IPV6 = 1 << 5,
    RESOLVE_OFFLINE = 1 << 6,
    RESOLVE_DISABLE_IPV4 = 1 << 7,
    RESOLVE_ALLOW_NAME_COLLISION = 1 << 8,
    RESOLVE_DISABLE_TRR = 1 << 9,
    RESOLVE_REFRESH_CACHE = 1 << 10,
    RESOLVE_IP_HINT = 1 << 11,
  };
  using DNSFlags = uint32_t;
  virtual nsresult IsSVCDomainNameFailed(const nsACString&, const nsACString&,
                                         bool* aResult) {
    *aResult = false;
    return NS_OK;
  }
};
