#pragma once
#include <cctype>
#include <cstdint>

namespace mozilla {
template <typename Char>
constexpr bool IsAsciiAlpha(Char c) {
  return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z');
}
template <typename Char>
constexpr bool IsAsciiDigit(Char c) {
  return c >= '0' && c <= '9';
}
template <typename Char>
constexpr bool IsAsciiAlphanumeric(Char c) {
  return IsAsciiAlpha(c) || IsAsciiDigit(c);
}
template <typename Char>
constexpr bool IsAsciiHexDigit(Char c) {
  return IsAsciiDigit(c) || (c >= 'a' && c <= 'f') || (c >= 'A' && c <= 'F');
}
template <typename Char>
constexpr bool IsAsciiWhitespace(Char c) {
  return c == ' ' || c == '\t' || c == '\n' || c == '\r' || c == '\f';
}
template <typename Char>
constexpr bool IsAsciiNullTerminated(const Char* s) {
  while (*s) {
    if (static_cast<uint32_t>(*s) > 0x7F) return false;
    ++s;
  }
  return true;
}
template <typename Char>
constexpr Char ToLowerCaseASCII(Char c) {
  return (c >= 'A' && c <= 'Z') ? Char(c + ('a' - 'A')) : c;
}
}  // namespace mozilla
