#pragma once
#include <cstddef>
#include <cstdint>
#include <vector>
#include <string>

namespace mozilla {
template <typename T>
class Span {
 public:
  constexpr Span() = default;
  constexpr Span(T* aPtr, size_t aLen) : mPtr(aPtr), mLen(aLen) {}
  template <size_t N>
  constexpr Span(T (&aArr)[N]) : mPtr(aArr), mLen(N) {}
  template <typename Container,
            typename = decltype(std::declval<Container&>().data()),
            typename = decltype(std::declval<Container&>().size())>
  Span(Container& c) : mPtr(c.data()), mLen(c.size()) {}
  template <typename Container,
            typename = decltype(std::declval<const Container&>().data()),
            typename = decltype(std::declval<const Container&>().size())>
  Span(const Container& c) : mPtr(c.data()), mLen(c.size()) {}

  T* Elements() const { return mPtr; }
  T* data() const { return mPtr; }
  size_t Length() const { return mLen; }
  size_t size() const { return mLen; }
  bool IsEmpty() const { return mLen == 0; }
  T& operator[](size_t i) const { return mPtr[i]; }
  T* begin() const { return mPtr; }
  T* end() const { return mPtr + mLen; }
  Span Subspan(size_t pos, size_t count = size_t(-1)) const {
    if (pos > mLen) pos = mLen;
    size_t rem = mLen - pos;
    if (count > rem) count = rem;
    return Span(mPtr + pos, count);
  }
  bool operator==(const Span& o) const {
    if (mLen != o.mLen) return false;
    for (size_t i = 0; i < mLen; ++i)
      if (!(mPtr[i] == o.mPtr[i])) return false;
    return true;
  }
  bool operator!=(const Span& o) const { return !(*this == o); }
 private:
  T* mPtr = nullptr;
  size_t mLen = 0;
};

template <typename T>
Span<T> MakeSpan(T* p, size_t n) {
  return Span<T>(p, n);
}
template <typename T>
Span<const uint8_t> AsBytes(Span<T> s) {
  return Span<const uint8_t>(reinterpret_cast<const uint8_t*>(s.data()),
                             s.size() * sizeof(T));
}

template <typename Container>
Span(Container& c) -> Span<std::remove_pointer_t<decltype(c.data())>>;
template <typename Container>
Span(const Container& c) -> Span<const std::remove_pointer_t<decltype(c.data())>>;
}  // namespace mozilla
