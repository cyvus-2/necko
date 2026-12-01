#pragma once
#include <cstdint>
#include <initializer_list>
#include <type_traits>

namespace mozilla {
template <typename T, typename Serialized = uint32_t>
class EnumSet {
 public:
  constexpr EnumSet() = default;
  constexpr EnumSet(T aVal) : mBitField(bitFor(aVal)) {}
  constexpr EnumSet(std::initializer_list<T> aList) {
    for (T v : aList) mBitField |= bitFor(v);
  }
  void operator+=(T aVal) { mBitField |= bitFor(aVal); }
  void operator-=(T aVal) { mBitField &= ~bitFor(aVal); }
  EnumSet operator+(T aVal) const {
    EnumSet r(*this);
    r += aVal;
    return r;
  }
  bool contains(T aVal) const { return (mBitField & bitFor(aVal)) != 0; }
  bool isEmpty() const { return mBitField == 0; }
  void clear() { mBitField = 0; }
  Serialized serialize() const { return mBitField; }
  bool operator==(const EnumSet& o) const { return mBitField == o.mBitField; }
  bool operator!=(const EnumSet& o) const { return mBitField != o.mBitField; }
 private:
  static constexpr Serialized bitFor(T aVal) {
    return Serialized(1) << static_cast<std::underlying_type_t<T>>(aVal);
  }
  Serialized mBitField = 0;
};
}  // namespace mozilla
