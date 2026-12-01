#pragma once
#include "mozilla/RefPtr.h"
namespace mozilla {
template <typename T>
using StaticRefPtr = RefPtr<T>;
template <typename T>
class StaticAutoPtr {
 public:
  StaticAutoPtr() = default;
  StaticAutoPtr(T* p) : mPtr(p) {}
  ~StaticAutoPtr() { delete mPtr; }
  StaticAutoPtr& operator=(T* p) { delete mPtr; mPtr = p; return *this; }
  T* get() const { return mPtr; }
  T* operator->() const { return mPtr; }
  operator T*() const { return mPtr; }
  explicit operator bool() const { return mPtr != nullptr; }
 private:
  T* mPtr = nullptr;
};
}  // namespace mozilla
