#pragma once
#include <memory>
#include "mozilla/RefPtr.h"

namespace mozilla {

class SupportsWeakPtr {
 public:
  SupportsWeakPtr() = default;
  virtual ~SupportsWeakPtr() {
    if (mSelf) *mSelf = nullptr;
  }
  std::shared_ptr<void*> GetWeakAnchor() const {
    if (!mSelf) {
      mSelf = std::make_shared<void*>(const_cast<SupportsWeakPtr*>(this));
    }
    return mSelf;
  }
 private:
  mutable std::shared_ptr<void*> mSelf;
};

template <typename T>
class WeakPtr {
 public:
  WeakPtr() = default;
  WeakPtr(std::nullptr_t) {}
  WeakPtr(T* aPtr) {
    if (aPtr) mAnchor = aPtr->GetWeakAnchor();
  }
  template <typename U, std::enable_if_t<std::is_convertible_v<U*, T*>, int> = 0>
  WeakPtr(const RefPtr<U>& aPtr) : WeakPtr(aPtr.get()) {}
  T* get() const {
    if (!mAnchor || !*mAnchor) return nullptr;
    return static_cast<T*>(static_cast<SupportsWeakPtr*>(*mAnchor));
  }
  operator T*() const { return get(); }
  T* operator->() const { return get(); }
  explicit operator bool() const { return get() != nullptr; }
 private:
  std::shared_ptr<void*> mAnchor;
};
}  // namespace mozilla
