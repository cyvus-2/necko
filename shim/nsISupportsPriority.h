#pragma once
#include <cstdint>
#include "nsISupports.h"

class nsISupportsPriority : public nsISupports {
 public:
  static constexpr int32_t PRIORITY_HIGHEST = -20;
  static constexpr int32_t PRIORITY_HIGH = -10;
  static constexpr int32_t PRIORITY_NORMAL = 0;
  static constexpr int32_t PRIORITY_LOW = 10;
  static constexpr int32_t PRIORITY_LOWEST = 20;
};
