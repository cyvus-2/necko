#pragma once
#include <cstdint>
#include <prinrval.h>
#include "ASpdySession.h"
#include "mozilla/StaticPrefs_network.h"
#include "mozilla/StaticPrefs_security.h"
#include "nsHttp.h"
#include "nsHttpConnectionMgr.h"
#include "nsHttpTransaction.h"
#include "nsIClassOfService.h"
#include "nsISupportsPriority.h"
#include "nsString.h"

namespace mozilla::net {
class nsHttpTransaction;

class nsHttpHandler {
 public:
  NS_INLINE_DECL_THREADSAFE_REFCOUNTING(nsHttpHandler)

  static already_AddRefed<nsHttpHandler> GetInstance() {
    return do_AddRef(Instance());
  }
  static nsHttpHandler* Instance() {
    static RefPtr<nsHttpHandler> sInst = new nsHttpHandler();
    return sInst.get();
  }

  bool IsHttp2Enabled() const { return StaticPrefs::network_http_http2_enabled(); }
  static bool IsHttp3Enabled() { return false; }
  bool IsBeforeLastActiveTabLoadOptimization(const mozilla::TimeStamp&) const { return false; }
  void NotifyActiveTabLoadOptimization() {}
  mozilla::TimeStamp GetLastActiveTabLoadOptimizationHit() const { return {}; }
  void SetLastActiveTabLoadOptimizationHit(const mozilla::TimeStamp&) {}
  bool IsHttp3VersionSupported(const nsACString&) const { return false; }
  bool IsHttp3Excluded(const nsACString&) const { return false; }
  uint32_t DefaultHpackBuffer() const {
    return StaticPrefs::network_http_http2_default_hpack_buffer();
  }
  uint32_t SpdyPushAllowance() const {
    return StaticPrefs::network_http_http2_push_allowance();
  }
  uint32_t SpdyPullAllowance() const {
    return StaticPrefs::network_http_http2_pull_allowance();
  }
  uint32_t DefaultSpdyConcurrent() const {
    return StaticPrefs::network_http_http2_default_concurrent();
  }
  uint32_t SpdySendingChunkSize() const {
    return StaticPrefs::network_http_http2_chunk_size();
  }
  PRIntervalTime SpdyTimeout() const {
    return PR_SecondsToInterval(StaticPrefs::network_http_http2_timeout());
  }
  PRIntervalTime SpdyPingThreshold() const {
    return PR_SecondsToInterval(StaticPrefs::network_http_http2_ping_threshold());
  }
  PRIntervalTime SpdyPingTimeout() const {
    return PR_SecondsToInterval(StaticPrefs::network_http_http2_ping_timeout());
  }
  uint32_t SpdySendBufferSize() const {
    return StaticPrefs::network_http_http2_send_buffer_size();
  }
  uint32_t MaxHttpResponseHeaderSize() const {
    return StaticPrefs::network_http_max_response_header_size();
  }
  bool EnforceHttp2TlsProfile() const {
    return StaticPrefs::network_http_http2_enforce_tls_profile();
  }
  bool IsH2MandatorySuiteEnabled() const {
    return StaticPrefs::network_http_http2_enforce_tls_profile();
  }
  bool CoalesceSpdy() const {
    return StaticPrefs::network_http_http2_coalesce_hostnames();
  }
  bool UseH2Deps() const {
    return StaticPrefs::network_http_http2_enabled_deps();
  }
  bool CriticalRequestPrioritization() const { return true; }
  bool AllowPush() const { return false; }
  bool AllowAltSvc() const { return false; }
  bool EnableWebsocketsOverHttp2() const { return false; }
  bool AllowExperiments() const { return false; }
  uint32_t NetworkChangedTimeout() const { return 5000; }
  void ExcludeHttp2(const nsHttpConnectionInfo*) {}
  nsresult InitiateTransaction(nsHttpTransaction*, int32_t) {
    return NS_ERROR_NOT_IMPLEMENTED;
  }
  SpdyInformation* SpdyInfo() {
    static SpdyInformation info;
    return &info;
  }
  static bool EchConfigEnabled(bool = false) {
    return StaticPrefs::network_dns_echconfig_enabled();
  }
  bool ECHConfigEnabled(bool = false) const {
    return StaticPrefs::network_dns_echconfig_enabled();
  }
  bool ECHConfigEnabledHttp3() const {
    return StaticPrefs::network_dns_echconfig_enabled();
  }
  nsHttpConnectionMgr* ConnMgr() const {
    static nsHttpConnectionMgr mgr;
    return &mgr;
  }
  const nsCString& UserAgent(bool = false) const {
    static const nsCString ua(
        "Mozilla/5.0 (X11; Linux x86_64; rv:160.0) Gecko/20100101 Firefox/160.0"_ns);
    return ua;
  }
  // Exact official Firefox 160.0.1 nsHttpHandler::UrgencyFromCoSFlags:
  static uint8_t UrgencyFromCoSFlags(uint32_t cos, int32_t aSupportsPriority) {
    uint8_t urgency;
    if (cos & nsIClassOfService::UrgentStart) {
      urgency = 1;
    } else if (cos & nsIClassOfService::Leader) {
      urgency = 2;
    } else if (cos & nsIClassOfService::Unblocked) {
      urgency = 3;
    } else if (cos & nsIClassOfService::Follower) {
      urgency = 4;
    } else if (cos & nsIClassOfService::Speculative) {
      urgency = 6;
    } else if (cos & nsIClassOfService::Background) {
      urgency = 6;
    } else if (cos & nsIClassOfService::Tail) {
      urgency = StaticPrefs::network_http_tailing_urgency();
    } else {
      urgency = 4;
    }
    int8_t adjustment = 0;
    if (StaticPrefs::network_fetchpriority_adjust_urgency()) {
      if (aSupportsPriority <= nsISupportsPriority::PRIORITY_HIGHEST) {
        adjustment = -2;
      } else if (aSupportsPriority <= nsISupportsPriority::PRIORITY_HIGH) {
        adjustment = -1;
      } else if (aSupportsPriority >= nsISupportsPriority::PRIORITY_LOWEST) {
        adjustment = 2;
      } else if (aSupportsPriority >= nsISupportsPriority::PRIORITY_LOW) {
        adjustment = 1;
      }
    }
    int16_t result = static_cast<int16_t>(urgency) + adjustment;
    if (result <= 0) return 0;
    if (result >= 6) return 6;
    return static_cast<uint8_t>(result);
  }
 private:
  ~nsHttpHandler() = default;
};

#define gHttpHandler (mozilla::net::nsHttpHandler::Instance())
}  // namespace mozilla::net
