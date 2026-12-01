#pragma once
#include "nsCOMPtr.h"
#include "nsISupports.h"

namespace mozilla::standalone {
nsISupports* GetServiceByContractID(const char* aContractId);
nsISupports* GetServiceByCID(const nsCID& aCid);
}  // namespace mozilla::standalone

struct do_GetService_helper {
  nsISupports* mObj = nullptr;
  template <class T>
  operator nsCOMPtr<T>() const {
    return nsCOMPtr<T>(static_cast<T*>(mObj));
  }
};

inline do_GetService_helper do_GetService(const char* aContractId,
                                          nsresult* aRv = nullptr) {
  nsISupports* obj = mozilla::standalone::GetServiceByContractID(aContractId);
  if (aRv) *aRv = obj ? NS_OK : NS_ERROR_NOT_AVAILABLE;
  return {obj};
}

inline do_GetService_helper do_GetService(const nsCID& aCid,
                                          nsresult* aRv = nullptr) {
  nsISupports* obj = mozilla::standalone::GetServiceByCID(aCid);
  if (aRv) *aRv = obj ? NS_OK : NS_ERROR_NOT_AVAILABLE;
  return {obj};
}
