#pragma once
#include <cstdint>
#include "nsISupports.h"

class nsILoadInfo : public nsISupports {
 public:
  enum IPAddressSpace : uint32_t {
    Unknown = 0,
    Local = 1,
    Private = 2,
    Public = 3,
  };
};
