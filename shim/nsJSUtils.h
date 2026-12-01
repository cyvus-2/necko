#pragma once
#include <cstdint>
#include "nsString.h"
struct JSContext;
struct JSCallingLocation {
  nsCString mFileName;
  uint32_t mLine = 0;
  uint32_t mColumn = 0;
  const nsCString& FileName() const { return mFileName; }
  static JSCallingLocation Get(JSContext*) { return {}; }
};
