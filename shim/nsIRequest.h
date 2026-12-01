#pragma once
#include <cstdint>
#include <prinrval.h>
#include "nsISupports.h"
#include "nsString.h"

class nsIRequest : public nsISupports {
 public:
  enum : uint32_t {
    LOAD_NORMAL = 0,
    LOAD_BACKGROUND = 1 << 0,
    LOAD_HTML_OBJECT_DATA = 1 << 1,
    LOAD_DOCUMENT_NEEDS_COOKIE = 1 << 2,
    LOAD_FROM_CACHE = 1 << 9,
    VALIDATE_ALWAYS = 1 << 11,
    VALIDATE_NEVER = 1 << 12,
    VALIDATE_ONCE_PER_SESSION = 1 << 13,
    LOAD_BYPASS_CACHE = 1 << 8,
  };
  enum TRRMode : uint32_t {
    TRR_DEFAULT_MODE = 0,
    TRR_DISABLED_MODE = 1,
    TRR_FIRST_MODE = 2,
    TRR_ONLY_MODE = 3,
  };
};
