#pragma once
#include "nsISupports.h"
#include "nsString.h"

#define NS_INETADDR_IID \
  {0x652b9ec5, 0xd159, 0x45d7, {0x91, 0x27, 0x26, 0xbb, 0x55, 0x94, 0x86, 0xcd}}

class nsINetAddr : public nsISupports {
 public:
  NS_INLINE_DECL_STATIC_IID(NS_INETADDR_IID)
  enum : uint16_t { FAMILY_INET = 1, FAMILY_INET6 = 2, FAMILY_LOCAL = 3 };
  virtual nsresult GetFamily(uint16_t* aFamily) = 0;
  virtual nsresult GetAddress(nsACString& aAddress) = 0;
  virtual nsresult GetPort(uint16_t* aPort) = 0;
  virtual nsresult GetFlow(uint32_t* aFlow) = 0;
  virtual nsresult GetScope(uint32_t* aScope) = 0;
  virtual nsresult GetIsV4Mapped(bool* aIsV4Mapped) = 0;
};
