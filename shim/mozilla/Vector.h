#pragma once
#include <algorithm>
#include <cstddef>
#include <utility>
#include <vector>

namespace mozilla {
template <typename T, size_t MinInlineCapacity = 0, typename AllocPolicy = void>
class Vector {
 public:
  Vector() {
    if (MinInlineCapacity) mVec.reserve(MinInlineCapacity);
  }
  size_t length() const { return mVec.size(); }
  bool empty() const { return mVec.empty(); }
  T& operator[](size_t i) { return mVec[i]; }
  const T& operator[](size_t i) const { return mVec[i]; }
  T* begin() { return mVec.data(); }
  T* end() { return mVec.data() + mVec.size(); }
  const T* begin() const { return mVec.data(); }
  const T* end() const { return mVec.data() + mVec.size(); }
  T& back() { return mVec.back(); }
  const T& back() const { return mVec.back(); }
  void clear() { mVec.clear(); }
  void clearAndFree() { mVec.clear(); mVec.shrink_to_fit(); }
  [[nodiscard]] bool reserve(size_t n) { mVec.reserve(n); return true; }
  [[nodiscard]] bool resize(size_t n) { mVec.resize(n); return true; }
  template <typename U>
  [[nodiscard]] bool append(U&& v) {
    mVec.push_back(std::forward<U>(v));
    return true;
  }
  template <typename U>
  [[nodiscard]] bool append(const U* p, size_t n) {
    mVec.insert(mVec.end(), p, p + n);
    return true;
  }
  template <typename... Args>
  [[nodiscard]] bool emplaceBack(Args&&... args) {
    mVec.emplace_back(std::forward<Args>(args)...);
    return true;
  }
  void erase(T* it) { mVec.erase(mVec.begin() + (it - mVec.data())); }
  void erase(T* first, T* last) {
    mVec.erase(mVec.begin() + (first - mVec.data()),
               mVec.begin() + (last - mVec.data()));
  }
  template <typename Pred>
  void eraseIf(Pred aPred) {
    mVec.erase(std::remove_if(mVec.begin(), mVec.end(), aPred), mVec.end());
  }
  template <typename U>
  [[nodiscard]] T* insert(T* pos, U&& val) {
    auto it = mVec.insert(mVec.begin() + (pos - mVec.data()), std::forward<U>(val));
    return &(*it);
  }
  void popBack() { mVec.pop_back(); }
  void swap(Vector& o) { mVec.swap(o.mVec); }
 private:
  std::vector<T> mVec;
};
}  // namespace mozilla
