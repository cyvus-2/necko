#pragma once
#include "nsThreadUtils.h"
#include "nsISocketTransport.h"
#include "nsString.h"
namespace mozilla::net {
class nsSocketTransportService {
 public:
  static bool IsTelemetryEnabledAndNotSleepPhase() { return false; }
  nsresult Dispatch(nsIRunnable* aEvent, uint32_t aFlags = 0) {
    return aEvent ? aEvent->Run() : NS_OK;
  }
  nsresult Dispatch(already_AddRefed<nsIRunnable> aEvent, uint32_t aFlags = 0) {
    RefPtr<nsIRunnable> r(std::move(aEvent));
    return r ? r->Run() : NS_OK;
  }
};
inline nsSocketTransportService* gSocketTransportService = nullptr;
}  // namespace mozilla::net
