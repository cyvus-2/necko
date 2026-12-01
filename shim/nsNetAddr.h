#pragma once
#include "nsINetAddr.h"
#include "mozilla/net/DNS.h"

namespace mozilla::net {
class nsNetAddr final : public nsINetAddr {
 public:
  NS_DECL_THREADSAFE_ISUPPORTS
  explicit nsNetAddr(const NetAddr* aAddr) {
    if (aAddr) mAddr = *aAddr;
  }
  nsresult GetFamily(uint16_t* aFamily) override {
    *aFamily = mAddr.raw.family;
    return NS_OK;
  }
  nsresult GetAddress(nsACString& aAddress) override {
    mAddr.ToString(aAddress);
    return NS_OK;
  }
  nsresult GetPort(uint16_t* aPort) override { return mAddr.GetPort(aPort); }
  nsresult GetFlow(uint32_t* aFlow) override {
    *aFlow = mAddr.inet6.flowinfo;
    return NS_OK;
  }
  nsresult GetScope(uint32_t* aScope) override {
    *aScope = mAddr.inet6.scope_id;
    return NS_OK;
  }
  nsresult GetIsV4Mapped(bool* aIsV4Mapped) override {
    *aIsV4Mapped = mAddr.IsIPAddrV4Mapped();
    return NS_OK;
  }
 private:
  ~nsNetAddr() override = default;
  NetAddr mAddr;
};
inline uint32_t nsNetAddr::AddRef() { return ++mRefCnt; }
inline uint32_t nsNetAddr::Release() {
  uint32_t c = --mRefCnt;
  if (c == 0) delete this;
  return c;
}
inline nsresult nsNetAddr::QueryInterface(REFNSIID aIID, void** aOut) {
  if (!aOut) return NS_ERROR_INVALID_POINTER;
  if (aIID.Equals(NS_GET_IID(nsINetAddr)) || aIID.Equals(NS_GET_IID(nsISupports))) {
    AddRef();
    *aOut = this;
    return NS_OK;
  }
  return NS_NOINTERFACE;
}
}  // namespace mozilla::net
using mozilla::net::nsNetAddr;
