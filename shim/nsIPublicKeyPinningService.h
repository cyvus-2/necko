#pragma once
#include "nsISupports.h"
#include "nsString.h"
class nsIPublicKeyPinningService : public nsISupports {
 public:
  enum : uint32_t {
    PINNING_DISABLED = 0,
    PINNING_ALLOW_USER_MITM = 1,
    PINNING_STRICT = 2,
    PINNING_ENFORCE_TEST_MODE = 3,
  };
};
#define NS_DECL_NSIPUBLICKEYPINNINGSERVICE
