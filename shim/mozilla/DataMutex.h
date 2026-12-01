#pragma once
#include <mutex>
#include <utility>

namespace mozilla {
template <typename T>
class DataMutex {
 public:
  template <typename... Args>
  explicit DataMutex(const char* /*aName*/, Args&&... aArgs)
      : mVal(std::forward<Args>(aArgs)...) {}
  class AutoLock {
   public:
    AutoLock(std::mutex& m, T& v) : mLock(m), mVal(v) {}
    T& ref() { return mVal; }
    T* operator->() { return &mVal; }
    T& operator*() { return mVal; }
   private:
    std::unique_lock<std::mutex> mLock;
    T& mVal;
  };
  AutoLock Lock() { return AutoLock(mMutex, mVal); }
 private:
  std::mutex mMutex;
  T mVal;
};
template <typename T>
using StaticDataMutex = DataMutex<T>;
}  // namespace mozilla
