#pragma once
#include "nsISupports.h"
#include "nsString.h"
#include "nsITRRSkipReason.h"

#define NS_IDNSRECORD_IID \
  {0xf92228ae, 0xc5fa, 0x4128, {0x8c, 0x22, 0x5c, 0xc3, 0xa2, 0x3b, 0x4b, 0x82}}

class nsIDNSRecord : public nsISupports {
 public:
  NS_INLINE_DECL_STATIC_IID(NS_IDNSRECORD_IID)
  virtual nsresult GetCanonicalName(nsACString& aOut) { return NS_ERROR_NOT_AVAILABLE; }
  virtual nsresult IsTRR(bool* aOut) { *aOut = false; return NS_OK; }
  virtual nsresult GetTtl(uint32_t* aOut) { *aOut = 0; return NS_OK; }
};
