#pragma once
#include <cstddef>
#include <deque>
#include <utility>

namespace mozilla {
template <typename T, size_t RequestedItemsPerPage = 64>
class Queue {
 public:
  void Push(const T& aVal) { mQ.push_back(aVal); }
  void Push(T&& aVal) { mQ.push_back(std::move(aVal)); }
  T Pop() {
    T v = std::move(mQ.front());
    mQ.pop_front();
    return v;
  }
  T& FirstElement() { return mQ.front(); }
  const T& FirstElement() const { return mQ.front(); }
  T& LastElement() { return mQ.back(); }
  bool IsEmpty() const { return mQ.empty(); }
  size_t Count() const { return mQ.size(); }
  void Clear() { mQ.clear(); }
 private:
  std::deque<T> mQ;
};
}  // namespace mozilla
