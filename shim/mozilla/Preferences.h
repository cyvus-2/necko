#pragma once
#include "nsString.h"
#include "nsError.h"

namespace mozilla {
class Preferences {
 public:
  static bool GetBool(const char*, bool aDefault = false) { return aDefault; }
  static int32_t GetInt(const char*, int32_t aDefault = 0) { return aDefault; }
  static uint32_t GetUint(const char*, uint32_t aDefault = 0) { return aDefault; }
  static nsresult GetCString(const char*, nsACString& aOut) {
    aOut.Truncate();
    return NS_ERROR_FAILURE;
  }
  static nsresult GetString(const char*, nsAString& aOut) {
    aOut.Truncate();
    return NS_ERROR_FAILURE;
  }
};
}  // namespace mozilla
