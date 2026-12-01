#pragma once
#include <mutex>

namespace mozilla {
class Mutex {
 public:
  explicit Mutex(const char* = nullptr) {}
  void Lock() { mMutex.lock(); }
  void Unlock() { mMutex.unlock(); }
  void AssertCurrentThreadOwns() const {}
  void AssertCurrentThreadIn() const {}
  std::mutex& Native() { return mMutex; }
 private:
  std::mutex mMutex;
};

using OffTheBooksMutex = Mutex;
using StaticMutex = Mutex;

class MutexAutoLock {
 public:
  explicit MutexAutoLock(Mutex& m) : mLock(m.Native()) {}
  explicit MutexAutoLock(Mutex& m, const std::adopt_lock_t&) : mLock(m.Native(), std::adopt_lock) {}
 private:
  std::unique_lock<std::mutex> mLock;
};
using StaticMutexAutoLock = MutexAutoLock;

class MutexAutoUnlock {
 public:
  explicit MutexAutoUnlock(Mutex& m) : mM(m) { mM.Unlock(); }
  ~MutexAutoUnlock() { mM.Lock(); }
 private:
  Mutex& mM;
};
}  // namespace mozilla
