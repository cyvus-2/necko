#pragma once
#include <optional>
#include <utility>

namespace mozilla {
struct Nothing {
  bool operator==(const Nothing&) const { return true; }
  bool operator!=(const Nothing&) const { return false; }
};

template <typename T>
class Maybe {
 public:
  constexpr Maybe() = default;
  constexpr Maybe(Nothing) {}
  constexpr Maybe(const T& v) : mOpt(v) {}
  constexpr Maybe(T&& v) : mOpt(std::move(v)) {}
  template <typename U>
  Maybe(const Maybe<U>& o) {
    if (o.isSome()) mOpt.emplace(o.ref());
  }

  bool isSome() const { return mOpt.has_value(); }
  bool isNothing() const { return !mOpt.has_value(); }
  explicit operator bool() const { return isSome(); }

  T& ref() { return *mOpt; }
  const T& ref() const { return *mOpt; }
  T& value() { return *mOpt; }
  const T& value() const { return *mOpt; }
  T* ptr() { return mOpt ? &(*mOpt) : nullptr; }
  const T* ptr() const { return mOpt ? &(*mOpt) : nullptr; }
  T* operator->() { return &(*mOpt); }
  const T* operator->() const { return &(*mOpt); }
  T& operator*() { return *mOpt; }
  const T& operator*() const { return *mOpt; }

  template <typename U>
  T valueOr(U&& aDefault) const {
    return mOpt ? *mOpt : static_cast<T>(std::forward<U>(aDefault));
  }
  T extract() {
    T tmp = std::move(*mOpt);
    mOpt.reset();
    return tmp;
  }
  template <typename... Args>
  void emplace(Args&&... args) {
    mOpt.emplace(std::forward<Args>(args)...);
  }
  void reset() { mOpt.reset(); }
  Maybe& operator=(Nothing) {
    mOpt.reset();
    return *this;
  }
  bool operator==(const Maybe& o) const { return mOpt == o.mOpt; }
  bool operator!=(const Maybe& o) const { return mOpt != o.mOpt; }
  bool operator==(Nothing) const { return isNothing(); }
  bool operator!=(Nothing) const { return isSome(); }

 private:
  std::optional<T> mOpt;
};

template <typename T>
Maybe<std::decay_t<T>> Some(T&& v) {
  return Maybe<std::decay_t<T>>(std::forward<T>(v));
}
}  // namespace mozilla
