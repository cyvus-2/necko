#pragma once
#include <cstddef>
#include <cstdint>
#include "nsError.h"

namespace mozilla::psm::abridged_certs {
inline bool certs_are_available() { return false; }
inline nsresult decompress(const uint8_t*, size_t, uint8_t*, size_t, size_t*) {
  return NS_ERROR_NOT_IMPLEMENTED;
}
}  // namespace mozilla::psm::abridged_certs
