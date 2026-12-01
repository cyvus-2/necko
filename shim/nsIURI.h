#pragma once
#include "nsISupports.h"
#include "nsString.h"
#define NS_IURI_IID \
  {0x92073a54, 0x6d78, 0x4f30, {0x91, 0x2d, 0x9b, 0xbd, 0x15, 0x45, 0x22, 0x05}}
class nsIURI : public nsISupports {
 public:
  NS_INLINE_DECL_STATIC_IID(NS_IURI_IID)
  virtual nsresult GetSpec(nsACString& aOut) { aOut.Truncate(); return NS_OK; }
  virtual nsresult GetAsciiSpec(nsACString& aOut) { return GetSpec(aOut); }
  virtual nsresult GetHost(nsACString& aOut) { aOut.Truncate(); return NS_OK; }
  virtual nsresult GetPort(int32_t* aOut) { *aOut = -1; return NS_OK; }
  virtual nsresult GetScheme(nsACString& aOut) { aOut.Truncate(); return NS_OK; }
  virtual nsresult GetPathQueryRef(nsACString& aOut) { aOut.Truncate(); return NS_OK; }
  virtual bool SchemeIs(const char* aScheme) {
    nsCString s;
    GetScheme(s);
    return aScheme && s.EqualsIgnoreCase(aScheme);
  }
};
