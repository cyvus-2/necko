#pragma once
#include "nsISupports.h"
#include "nsCOMPtr.h"

#define NS_IINTERFACEREQUESTOR_IID \
  {0x033a1470, 0x8b2a, 0x11d3, {0xaf, 0x88, 0x00, 0xa0, 0x24, 0xff, 0xc0, 0x8c}}

class nsIInterfaceRequestor : public nsISupports {
 public:
  NS_INLINE_DECL_STATIC_IID(NS_IINTERFACEREQUESTOR_IID)
  virtual nsresult GetInterface(REFNSIID aIID, void** aResult) = 0;
};

struct do_GetInterface_helper {
  nsISupports* mRaw;
  template <class T>
  operator nsCOMPtr<T>() const {
    return nullptr;
  }
};
inline do_GetInterface_helper do_GetInterface(nsISupports* aRaw) { return {aRaw}; }
