#pragma once
#include <cstddef>
#include <iterator>
namespace mozilla {
template <typename T, size_t N>
constexpr size_t ArrayLength(T (&)[N]) { return N; }
template <typename T, size_t N>
constexpr T* ArrayEnd(T (&aArr)[N]) { return aArr + N; }
template <typename T>
inline bool ArrayEqual(const T* aFirst, const T* aSecond, size_t aLength) {
  for (size_t i = 0; i < aLength; ++i)
    if (!(aFirst[i] == aSecond[i])) return false;
  return true;
}
}  // namespace mozilla
