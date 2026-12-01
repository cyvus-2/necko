#pragma once
#include <cstdint>
#include "nsISupports.h"

class nsISocketProvider : public nsISupports {
 public:
  enum : uint32_t {
    PROXY_RESOLVES_HOST = 1 << 0,
    ANONYMOUS_CONNECT = 1 << 1,
    NO_PERMANENT_STORAGE = 1 << 2,
    MITM_OK = 1 << 3,
    BE_CONSERVATIVE = 1 << 4,
    IS_RETRY = 1 << 5,
    DONT_TRY_ECH = 1 << 6,
  };
};
