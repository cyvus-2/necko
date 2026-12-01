#pragma once
#include "nsCOMPtr.h"
#include "nsISupports.h"
class nsIObserver : public nsISupports {
 public:
  virtual nsresult Observe(nsISupports*, const char*, const char16_t*) = 0;
};
class nsIObserverService : public nsISupports {
 public:
  virtual nsresult AddObserver(nsIObserver*, const char*, bool) { return NS_OK; }
  virtual nsresult RemoveObserver(nsIObserver*, const char*) { return NS_OK; }
};
namespace mozilla::services {
inline nsCOMPtr<nsIObserverService> GetObserverService() { return nullptr; }
}  // namespace mozilla::services
