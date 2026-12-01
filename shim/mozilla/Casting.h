#pragma once
#include <cstdint>
#include <type_traits>
#include <cstring>

namespace mozilla {
template <typename To, typename From>
inline To BitwiseCast(const From& aFrom) {
  static_assert(sizeof(To) == sizeof(From), "size mismatch");
  To to;
  std::memcpy(&to, &aFrom, sizeof(To));
  return to;
}
template <typename To, typename From>
inline To AssertedCast(From aFrom) {
  return static_cast<To>(aFrom);
}
template <typename T>
inline T SaturatingAdd(T a, T b) {
  return a + b;
}
}  // namespace mozilla
