#pragma once
#include <cstdint>
#include "nsISupports.h"
#include "nsString.h"
class nsICacheEntry : public nsISupports {
 public:
  virtual nsresult GetDataSize(int64_t* aOut) { *aOut = 0; return NS_OK; }
  virtual nsresult GetMetaDataElement(const char*, char** aOut) { *aOut = nullptr; return NS_ERROR_NOT_AVAILABLE; }
  virtual nsresult SetMetaDataElement(const char*, const char*) { return NS_OK; }
  virtual nsresult GetExpirationTime(uint32_t* aOut) { *aOut = 0; return NS_OK; }
  virtual nsresult GetLastModified(uint32_t* aOut) { *aOut = 0; return NS_OK; }
  virtual nsresult GetFetchCount(int32_t* aOut) { *aOut = 0; return NS_OK; }
  virtual nsresult GetKey(nsACString& aOut) { aOut.Truncate(); return NS_OK; }
  virtual nsresult GetPersistent(bool* aOut) { *aOut = false; return NS_OK; }
};
