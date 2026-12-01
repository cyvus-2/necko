#pragma once
#include <cstddef>
#include <type_traits>
#include <utility>

template <class T>
class already_AddRefed {
 public:
  already_AddRefed() : mRawPtr(nullptr) {}
  already_AddRefed(std::nullptr_t) : mRawPtr(nullptr) {}
  explicit already_AddRefed(T* aRawPtr) : mRawPtr(aRawPtr) {}
  already_AddRefed(already_AddRefed&& aOther) noexcept : mRawPtr(aOther.take()) {}
  template <class U, std::enable_if_t<std::is_convertible_v<U*, T*>, int> = 0>
  already_AddRefed(already_AddRefed<U>&& aOther) noexcept : mRawPtr(aOther.take()) {}
  ~already_AddRefed() {
    if (mRawPtr) mRawPtr->Release();
  }
  T* take() {
    T* p = mRawPtr;
    mRawPtr = nullptr;
    return p;
  }
  T* get() const { return mRawPtr; }
  explicit operator bool() const { return mRawPtr != nullptr; }
  already_AddRefed& operator=(already_AddRefed&& aOther) noexcept {
    if (mRawPtr) mRawPtr->Release();
    mRawPtr = aOther.take();
    return *this;
  }
 private:
  already_AddRefed(const already_AddRefed&) = delete;
  T* mRawPtr;
};

template <class T>
class RefPtr {
 public:
  RefPtr() : mRawPtr(nullptr) {}
  RefPtr(std::nullptr_t) : mRawPtr(nullptr) {}
  RefPtr(T* aRawPtr) : mRawPtr(aRawPtr) {
    if (mRawPtr) mRawPtr->AddRef();
  }
  RefPtr(const RefPtr& aOther) : mRawPtr(aOther.mRawPtr) {
    if (mRawPtr) mRawPtr->AddRef();
  }
  RefPtr(RefPtr&& aOther) noexcept : mRawPtr(aOther.mRawPtr) {
    aOther.mRawPtr = nullptr;
  }
  template <class U, std::enable_if_t<std::is_convertible_v<U*, T*>, int> = 0>
  RefPtr(const RefPtr<U>& aOther) : mRawPtr(aOther.get()) {
    if (mRawPtr) mRawPtr->AddRef();
  }
  template <class U, std::enable_if_t<std::is_convertible_v<U*, T*>, int> = 0>
  RefPtr(RefPtr<U>&& aOther) noexcept : mRawPtr(aOther.forget().take()) {}
  RefPtr(already_AddRefed<T>&& aOther) noexcept : mRawPtr(aOther.take()) {}
  template <class U, std::enable_if_t<std::is_convertible_v<U*, T*>, int> = 0>
  RefPtr(already_AddRefed<U>&& aOther) noexcept : mRawPtr(aOther.take()) {}

  ~RefPtr() {
    if (mRawPtr) mRawPtr->Release();
  }

  RefPtr& operator=(std::nullptr_t) {
    if (mRawPtr) mRawPtr->Release();
    mRawPtr = nullptr;
    return *this;
  }
  RefPtr& operator=(T* aRawPtr) {
    if (aRawPtr) aRawPtr->AddRef();
    if (mRawPtr) mRawPtr->Release();
    mRawPtr = aRawPtr;
    return *this;
  }
  RefPtr& operator=(const RefPtr& aOther) { return operator=(aOther.mRawPtr); }
  template <class U, std::enable_if_t<std::is_convertible_v<U*, T*>, int> = 0>
  RefPtr& operator=(const RefPtr<U>& aOther) { return operator=(aOther.get()); }
  RefPtr& operator=(RefPtr&& aOther) noexcept {
    if (this != &aOther) {
      if (mRawPtr) mRawPtr->Release();
      mRawPtr = aOther.mRawPtr;
      aOther.mRawPtr = nullptr;
    }
    return *this;
  }
  RefPtr& operator=(already_AddRefed<T>&& aOther) noexcept {
    if (mRawPtr) mRawPtr->Release();
    mRawPtr = aOther.take();
    return *this;
  }
  template <class U, std::enable_if_t<std::is_convertible_v<U*, T*>, int> = 0>
  RefPtr& operator=(already_AddRefed<U>&& aOther) noexcept {
    if (mRawPtr) mRawPtr->Release();
    mRawPtr = aOther.take();
    return *this;
  }

  T* get() const { return mRawPtr; }
  operator T*() const { return mRawPtr; }
  T* operator->() const { return mRawPtr; }
  T& operator*() const { return *mRawPtr; }
  explicit operator bool() const { return mRawPtr != nullptr; }
  bool operator==(const RefPtr& o) const { return mRawPtr == o.mRawPtr; }
  bool operator!=(const RefPtr& o) const { return mRawPtr != o.mRawPtr; }
  bool operator==(T* p) const { return mRawPtr == p; }
  bool operator!=(T* p) const { return mRawPtr != p; }
  bool operator==(std::nullptr_t) const { return mRawPtr == nullptr; }
  bool operator!=(std::nullptr_t) const { return mRawPtr != nullptr; }

  already_AddRefed<T> forget() {
    T* p = mRawPtr;
    mRawPtr = nullptr;
    return already_AddRefed<T>(p);
  }
  void forget(T** aOut) {
    *aOut = mRawPtr;
    mRawPtr = nullptr;
  }
  void swap(RefPtr& aOther) { std::swap(mRawPtr, aOther.mRawPtr); }
  T** StartAssignment() {
    if (mRawPtr) {
      mRawPtr->Release();
      mRawPtr = nullptr;
    }
    return &mRawPtr;
  }
 private:
  T* mRawPtr;
};

template <class T>
inline already_AddRefed<T> do_AddRef(T* aObj) {
  if (aObj) aObj->AddRef();
  return already_AddRefed<T>(aObj);
}
template <class T>
inline already_AddRefed<T> do_AddRef(const RefPtr<T>& aObj) {
  return do_AddRef(aObj.get());
}
template <class T>
inline T** getter_AddRefs(RefPtr<T>& aPtr) {
  return aPtr.StartAssignment();
}
namespace mozilla {
template <class T, class... Args>
RefPtr<T> MakeRefPtr(Args&&... aArgs) {
  return RefPtr<T>(new T(std::forward<Args>(aArgs)...));
}
template <class T, class... Args>
already_AddRefed<T> MakeAndAddRef(Args&&... aArgs) {
  return do_AddRef(new T(std::forward<Args>(aArgs)...));
}
}  // namespace mozilla
using mozilla::MakeAndAddRef;
using mozilla::MakeRefPtr;
