#pragma once
#include <deque>
#include <memory>
#include "mozilla/MemoryReporting.h"
#include "mozilla/RefPtr.h"

template <typename T>
class nsDequeFunctor {
 public:
  virtual ~nsDequeFunctor() = default;
  virtual void operator()(T* aObj) = 0;
};

template <typename T>
class nsDeque {
 public:
  explicit nsDeque(nsDequeFunctor<T>* aDeallocator = nullptr)
      : mDeallocator(aDeallocator) {}
  ~nsDeque() {
    if (mDeallocator) {
      for (T* p : mItems) (*mDeallocator)(p);
    }
  }
  void Push(T* aItem) { mItems.push_back(aItem); }
  void PushFront(T* aItem) { mItems.push_front(aItem); }
  T* Pop() {
    if (mItems.empty()) return nullptr;
    T* p = mItems.back();
    mItems.pop_back();
    return p;
  }
  T* PopFront() {
    if (mItems.empty()) return nullptr;
    T* p = mItems.front();
    mItems.pop_front();
    return p;
  }
  T* Peek() const { return mItems.empty() ? nullptr : mItems.back(); }
  T* PeekFront() const { return mItems.empty() ? nullptr : mItems.front(); }
  T* ObjectAt(size_t i) const { return i < mItems.size() ? mItems[i] : nullptr; }
  size_t GetSize() const { return mItems.size(); }
  bool IsEmpty() const { return mItems.empty(); }
  void Erase() { mItems.clear(); }
  size_t SizeOfIncludingThis(mozilla::MallocSizeOf) const { return 0; }
  auto begin() const { return mItems.begin(); }
  auto end() const { return mItems.end(); }
  auto begin() { return mItems.begin(); }
  auto end() { return mItems.end(); }
 private:
  std::deque<T*> mItems;
  std::unique_ptr<nsDequeFunctor<T>> mDeallocator;
};
