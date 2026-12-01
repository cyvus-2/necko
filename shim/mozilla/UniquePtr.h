#pragma once
#include <memory>
#include <utility>

namespace mozilla {
template <typename T>
using DefaultDelete = std::default_delete<T>;

template <typename T, typename D = DefaultDelete<T>>
using UniquePtr = std::unique_ptr<T, D>;

template <typename T, typename... Args>
UniquePtr<T> MakeUnique(Args&&... args) {
  return std::make_unique<T>(std::forward<Args>(args)...);
}

template <typename T>
UniquePtr<T[]> MakeUnique(size_t n) {
  return std::make_unique<T[]>(n);
}

template <typename T>
UniquePtr<T[]> MakeUniqueFallible(size_t n) {
  return UniquePtr<T[]>(new (std::nothrow) T[n]());
}
}  // namespace mozilla
