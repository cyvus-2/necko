#pragma once
#include <utility>

namespace mozilla {
template <typename F>
class ScopeExit {
 public:
  explicit ScopeExit(F&& f) : mFunc(std::move(f)) {}
  ScopeExit(ScopeExit&& o) noexcept : mFunc(std::move(o.mFunc)), mRun(o.mRun) {
    o.mRun = false;
  }
  ~ScopeExit() {
    if (mRun) mFunc();
  }
  void release() { mRun = false; }
 private:
  F mFunc;
  bool mRun = true;
};

template <typename F>
ScopeExit<F> MakeScopeExit(F&& f) {
  return ScopeExit<F>(std::forward<F>(f));
}
}  // namespace mozilla
