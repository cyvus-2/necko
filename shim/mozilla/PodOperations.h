#pragma once
#include <cstring>
namespace mozilla {
template <typename T>
inline void PodZero(T* aT) { std::memset(aT, 0, sizeof(T)); }
template <typename T>
inline void PodZero(T* aT, size_t aNElem) { std::memset(aT, 0, aNElem * sizeof(T)); }
template <typename T>
inline void PodCopy(T* aDst, const T* aSrc, size_t aNElem) {
  std::memcpy(aDst, aSrc, aNElem * sizeof(T));
}
template <typename T>
inline bool PodEqual(const T* aA, const T* aB, size_t aNElem) {
  return std::memcmp(aA, aB, aNElem * sizeof(T)) == 0;
}
}  // namespace mozilla
