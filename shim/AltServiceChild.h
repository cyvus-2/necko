#pragma once
#include <cstdint>
#include "nsString.h"
#include "mozilla/OriginAttributes.h"
class nsIInterfaceRequestor;
namespace mozilla::net {
class nsProxyInfo;
class nsHttpConnectionInfo;
class AltServiceChild {
 public:
  static void ProcessHeader(const nsACString&, const nsACString&,
                            const nsACString&, int32_t, const nsACString&,
                            bool, nsIInterfaceRequestor*, nsProxyInfo*,
                            uint32_t, const OriginAttributes&,
                            nsHttpConnectionInfo* = nullptr) {}
};
class AltSvcMapping {
 public:
  static void ProcessHeader(const nsACString&, const nsACString&,
                            const nsACString&, int32_t, const nsACString&,
                            bool, nsIInterfaceRequestor*, nsProxyInfo*,
                            uint32_t, const OriginAttributes&,
                            nsHttpConnectionInfo* = nullptr) {}
};
}  // namespace mozilla::net
