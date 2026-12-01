#pragma once
#include <cstdint>
#include <limits>
#include <type_traits>

namespace mozilla {
template <typename T>
class CheckedInt {
 public:
  constexpr CheckedInt() : mVal(0), mValid(true) {}
  constexpr CheckedInt(T v) : mVal(v), mValid(true) {}
  template <typename U, std::enable_if_t<std::is_integral_v<U>, int> = 0>
  constexpr CheckedInt(U v) {
    if constexpr (std::is_signed_v<U> && !std::is_signed_v<T>) {
      mValid = v >= 0 && static_cast<uint64_t>(v) <= std::numeric_limits<T>::max();
    } else if constexpr (!std::is_signed_v<U> && std::is_signed_v<T>) {
      mValid = v <= static_cast<uint64_t>(std::numeric_limits<T>::max());
    } else {
      mValid = v >= std::numeric_limits<T>::min() && v <= std::numeric_limits<T>::max();
    }
    mVal = mValid ? static_cast<T>(v) : 0;
  }
  constexpr bool isValid() const { return mValid; }
  constexpr T value() const { return mVal; }
  constexpr CheckedInt operator+(const CheckedInt& o) const {
    T res{};
    bool ok = mValid && o.mValid && !__builtin_add_overflow(mVal, o.mVal, &res);
    CheckedInt r; r.mVal = res; r.mValid = ok; return r;
  }
  constexpr CheckedInt operator-(const CheckedInt& o) const {
    T res{};
    bool ok = mValid && o.mValid && !__builtin_sub_overflow(mVal, o.mVal, &res);
    CheckedInt r; r.mVal = res; r.mValid = ok; return r;
  }
  constexpr CheckedInt operator*(const CheckedInt& o) const {
    T res{};
    bool ok = mValid && o.mValid && !__builtin_mul_overflow(mVal, o.mVal, &res);
    CheckedInt r; r.mVal = res; r.mValid = ok; return r;
  }
  CheckedInt& operator+=(const CheckedInt& o) { return *this = (*this + o); }
  CheckedInt& operator-=(const CheckedInt& o) { return *this = (*this - o); }
  CheckedInt& operator*=(const CheckedInt& o) { return *this = (*this * o); }
  constexpr bool operator==(const CheckedInt& o) const { return mValid && o.mValid && mVal == o.mVal; }
  constexpr bool operator!=(const CheckedInt& o) const { return !(*this == o); }
 private:
  T mVal = 0;
  bool mValid = false;
};
}  // namespace mozilla
