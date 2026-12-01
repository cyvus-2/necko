#pragma once
#include <cstdint>
#include "nsError.h"
#include "nsHttpConnectionInfo.h"
#include "nsString.h"

namespace mozilla::net {
class HttpConnectionBase;
class nsHttpConnectionMgr {
 public:
  uint64_t CurrentBrowserId() const { return 0; }
  uint16_t MaxRequestDelay() const { return 10; }
  nsresult ProcessPendingQ(nsHttpConnectionInfo* = nullptr) { return NS_OK; }
  void RegisterOriginCoalescingKey(HttpConnectionBase*, const nsACString&, int32_t) {}
  void ReportSpdyConnection(HttpConnectionBase*, bool, bool) {}
  nsresult ReclaimConnection(HttpConnectionBase*) { return NS_OK; }
};
}  // namespace mozilla::net
