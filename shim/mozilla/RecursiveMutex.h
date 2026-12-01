#pragma once
#include <mutex>

namespace mozilla {
class RecursiveMutex {
 public:
  explicit RecursiveMutex(const char* = nullptr) {}
  void Lock() const { mMutex.lock(); }
  void Unlock() const { mMutex.unlock(); }
  void AssertCurrentThreadIn() const {}
  void AssertCurrentThreadOwns() const {}
  std::recursive_mutex& Native() const { return mMutex; }
 private:
  mutable std::recursive_mutex mMutex;
};

class RecursiveMutexAutoLock {
 public:
  explicit RecursiveMutexAutoLock(const RecursiveMutex& m) : mLock(m.Native()) {}
 private:
  std::unique_lock<std::recursive_mutex> mLock;
};
}  // namespace mozilla
