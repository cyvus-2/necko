#pragma once
#include "nsILoadInfo.h"
#include "nsISupports.h"
#include "nsString.h"
class nsIOService : public nsISupports {
 public:
  static bool UseSocketProcess() { return false; }
  template <typename T>
  nsresult GetOverridenIpAddressSpace(nsILoadInfo::IPAddressSpace*, const T&) {
    return NS_ERROR_NOT_AVAILABLE;
  }
};
inline nsIOService* gIOService = nullptr;
