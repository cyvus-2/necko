#pragma once
#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <utility>
#include <vector>

#include "mozilla/MemoryReporting.h"
#include "mozilla/Span.h"
#include "mozilla/fallible.h"

template <typename T>
class nsTArray : public std::vector<T> {
 public:
  using base = std::vector<T>;
  using elem_type = T;
  using index_type = size_t;
  static constexpr index_type NoIndex = static_cast<index_type>(-1);

  using base::base;
  nsTArray() = default;
  nsTArray(const nsTArray&) = default;
  nsTArray(nsTArray&&) noexcept = default;
  nsTArray& operator=(const nsTArray&) = default;
  nsTArray& operator=(nsTArray&&) noexcept = default;
  explicit nsTArray(size_t aCapacity) { this->reserve(aCapacity); }
  nsTArray(const T* aData, size_t aLen) : base(aData, aData + aLen) {}
  explicit nsTArray(mozilla::Span<const T> aSpan)
      : base(aSpan.data(), aSpan.data() + aSpan.size()) {}
  explicit nsTArray(mozilla::Span<T> aSpan)
      : base(aSpan.data(), aSpan.data() + aSpan.size()) {}

  nsTArray Clone() const { return *this; }

  size_t Length() const { return this->size(); }
  bool IsEmpty() const { return this->empty(); }
  T* Elements() { return this->data(); }
  const T* Elements() const { return this->data(); }
  T& ElementAt(size_t i) { return (*this)[i]; }
  const T& ElementAt(size_t i) const { return (*this)[i]; }
  T& SafeElementAt(size_t i, T& def) { return i < this->size() ? (*this)[i] : def; }
  T& LastElement() { return this->back(); }
  const T& LastElement() const { return this->back(); }
  T PopLastElement() {
    T v = std::move(this->back());
    this->pop_back();
    return v;
  }

  void Clear() { this->clear(); }
  void ClearAndRetainStorage() { this->clear(); }
  void TruncateLength(size_t n) { this->resize(n); }
  bool SetLength(size_t n, const mozilla::fallible_t&) {
    try {
      this->resize(n);
      return true;
    } catch (...) {
      return false;
    }
  }
  void SetLength(size_t n) { this->resize(n); }
  void SetCapacity(size_t n) { this->reserve(n); }
  bool SetCapacity(size_t n, const mozilla::fallible_t&) {
    try {
      this->reserve(n);
      return true;
    } catch (...) {
      return false;
    }
  }
  size_t Capacity() const { return this->capacity(); }

  T* AppendElement() {
    this->emplace_back();
    return &this->back();
  }
  template <typename U>
  T* AppendElement(U&& aItem) {
    this->push_back(std::forward<U>(aItem));
    return &this->back();
  }
  template <typename U>
  T* AppendElement(U&& aItem, const mozilla::fallible_t&) {
    try {
      this->push_back(std::forward<U>(aItem));
      return &this->back();
    } catch (...) {
      return nullptr;
    }
  }
  template <typename... Args>
  T* EmplaceBack(Args&&... aArgs) {
    this->emplace_back(std::forward<Args>(aArgs)...);
    return &this->back();
  }
  void AppendElements(const T* aArray, size_t aLen) {
    this->insert(this->end(), aArray, aArray + aLen);
  }
  bool AppendElements(const T* aArray, size_t aLen, const mozilla::fallible_t&) {
    try {
      this->insert(this->end(), aArray, aArray + aLen);
      return true;
    } catch (...) {
      return false;
    }
  }
  void AppendElements(const nsTArray<T>& aOther) {
    this->insert(this->end(), aOther.begin(), aOther.end());
  }
  void AppendElements(nsTArray<T>&& aOther) {
    for (auto& x : aOther) this->push_back(std::move(x));
    aOther.clear();
  }
  template <typename U>
  T* InsertElementAt(size_t aIdx, U&& aItem) {
    auto it = this->insert(this->begin() + aIdx, std::forward<U>(aItem));
    return &(*it);
  }
  void RemoveElementAt(size_t aIdx) { this->erase(this->begin() + aIdx); }
  void RemoveElementsAt(size_t aIdx, size_t aCount) {
    this->erase(this->begin() + aIdx, this->begin() + aIdx + aCount);
  }
  template <typename U>
  size_t IndexOf(const U& aItem, size_t aStart = 0) const {
    for (size_t i = aStart; i < this->size(); ++i)
      if ((*this)[i] == aItem) return i;
    return NoIndex;
  }
  template <typename U, typename Comp>
  size_t IndexOf(const U& aItem, size_t aStart, const Comp& aComp) const {
    for (size_t i = aStart; i < this->size(); ++i)
      if (aComp.Equals((*this)[i], aItem)) return i;
    return NoIndex;
  }
  template <typename U>
  bool Contains(const U& aItem) const {
    return IndexOf(aItem) != NoIndex;
  }
  template <typename U>
  bool RemoveElement(const U& aItem) {
    size_t idx = IndexOf(aItem);
    if (idx == NoIndex) return false;
    RemoveElementAt(idx);
    return true;
  }
  template <typename Pred>
  void RemoveElementsBy(Pred aPred) {
    this->erase(std::remove_if(this->begin(), this->end(), aPred), this->end());
  }
  template <typename Comp>
  void Sort(const Comp& aComp) {
    std::sort(this->begin(), this->end(),
              [&](const T& a, const T& b) { return aComp.LessThan(a, b); });
  }
  void Sort() { std::sort(this->begin(), this->end()); }
  void SwapElements(nsTArray<T>& aOther) { this->swap(aOther); }
  size_t ShallowSizeOfExcludingThis(mozilla::MallocSizeOf) const { return 0; }
  size_t ShallowSizeOfIncludingThis(mozilla::MallocSizeOf) const { return 0; }
};

template <typename T>
using CopyableTArray = nsTArray<T>;

template <typename T>
using FallibleTArray = nsTArray<T>;

template <typename T, size_t N>
class AutoTArray : public nsTArray<T> {
 public:
  using nsTArray<T>::nsTArray;
  AutoTArray() { this->reserve(N); }
};

template <typename T, size_t N>
using CopyableAutoTArray = AutoTArray<T, N>;
