#pragma once
#include <atomic>

namespace mozilla {
enum MemoryOrdering { Relaxed, ReleaseAcquire, SequentiallyConsistent };

template <typename T, MemoryOrdering = SequentiallyConsistent>
class Atomic {
 public:
  Atomic() : mVal{} {}
  Atomic(T v) : mVal(v) {}
  Atomic(const Atomic& o) : mVal(o.mVal.load()) {}
  Atomic& operator=(T v) { mVal.store(v); return *this; }
  Atomic& operator=(const Atomic& o) { mVal.store(o.mVal.load()); return *this; }
  operator T() const { return mVal.load(); }
  T operator++() { return ++mVal; }
  T operator++(int) { return mVal++; }
  T operator--() { return --mVal; }
  T operator--(int) { return mVal--; }
  T operator+=(T v) { return mVal += v; }
  T operator-=(T v) { return mVal -= v; }
  T exchange(T v) { return mVal.exchange(v); }
  bool compareExchange(T expected, T desired) {
    return mVal.compare_exchange_strong(expected, desired);
  }
 private:
  std::atomic<T> mVal;
};
}  // namespace mozilla
