#pragma once
#include "nsCOMPtr.h"
#include "nsISupports.h"
#include "nsString.h"
class nsIURI;

class nsIProxyInfo : public nsISupports {
 public:
  enum : uint32_t {
    TRANSPARENT_PROXY_RESOLVES_HOST = 1 << 0,
  };
  virtual nsresult GetFlags(uint32_t* aOut) { *aOut = 0; return NS_OK; }
};

class nsIHttpChannelInternal : public nsISupports {
 public:
  enum ProxyDNSStrategy : uint32_t {
    ORIGIN = 0,
    PROXY = 1,
    PROXY_WITH_FALLBACK = 2,
    PROXY_DNS_STRATEGY_ORIGIN = 0,
    PROXY_DNS_STRATEGY_PROXY = 1,
    PROXY_DNS_STRATEGY_PROXY_WITH_FALLBACK = 2,
  };
  enum : uint32_t {
    FETCH_CACHE_MODE_DEFAULT = 0,
    FETCH_CACHE_MODE_NO_STORE = 1,
    FETCH_CACHE_MODE_RELOAD = 2,
    FETCH_CACHE_MODE_NO_CACHE = 3,
    FETCH_CACHE_MODE_FORCE_CACHE = 4,
    FETCH_CACHE_MODE_ONLY_IF_CACHED = 5,
  };
};
