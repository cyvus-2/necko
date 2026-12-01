#pragma once
#include <cstdint>
#include <pk11pub.h>
#include "mozilla/Maybe.h"

namespace mozilla {
inline Maybe<uint64_t> RandomUint64() {
  uint64_t val = 0;
  if (PK11_GenerateRandom(reinterpret_cast<unsigned char*>(&val), sizeof(val)) ==
      SECSuccess) {
    return Some(val);
  }
  return Nothing();
}
}  // namespace mozilla
