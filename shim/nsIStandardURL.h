#pragma once
#include <cstdint>
#include "nsIURI.h"
class nsIURIMutator;
class nsIStandardURL : public nsIURI {
 public:
  enum : uint32_t {
    URLTYPE_STANDARD = 1,
    URLTYPE_AUTHORITY = 2,
    URLTYPE_NO_AUTHORITY = 3,
  };
};
class nsIStandardURLMutator : public nsISupports {
 public:
  virtual nsresult Init(uint32_t, int32_t, const nsACString&, const char*, nsIURI*, nsIURIMutator** = nullptr) {
    return NS_ERROR_NOT_IMPLEMENTED;
  }
};
