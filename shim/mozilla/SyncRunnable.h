#pragma once
#include "nsThreadUtils.h"
namespace mozilla {
class SyncRunnable {
 public:
  static nsresult DispatchToThread(nsIEventTarget*, nsIRunnable* r, bool = true) {
    return r ? r->Run() : NS_OK;
  }
  static nsresult DispatchToThread(nsIEventTarget*, already_AddRefed<nsIRunnable> r,
                                   bool = true) {
    RefPtr<nsIRunnable> run(std::move(r));
    return run ? run->Run() : NS_OK;
  }
};
}  // namespace mozilla
