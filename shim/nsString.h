#pragma once
#include <algorithm>
#include <charconv>
#include <cstdarg>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>
#include <string_view>
#include <vector>

#include "mozilla/Assertions.h"
#include "mozilla/MemoryReporting.h"
#include "mozilla/Result.h"
#include "mozilla/Span.h"
#include "mozilla/fallible.h"
#include "nscore.h"

constexpr int32_t kNotFound = -1;

class nsCString : public std::string {
 public:
  using char_type = char;
  using size_type = size_t;
  using std::string::string;
  nsCString() = default;
  nsCString(const std::string& s) : std::string(s) {}
  nsCString(std::string&& s) : std::string(std::move(s)) {}
  nsCString(std::string_view sv) : std::string(sv) {}
  nsCString(const char* aData, size_t aLen)
      : std::string(aData ? aData : "", aData ? aLen : 0) {}

  uint32_t Length() const { return static_cast<uint32_t>(size()); }
  bool IsEmpty() const { return empty(); }
  bool IsVoid() const { return mIsVoid; }
  void SetIsVoid(bool v) {
    mIsVoid = v;
    if (v) clear();
  }
  const char* get() const { return c_str(); }
  const char* Data() const { return data(); }
  const char* BeginReading() const { return data(); }
  const char* EndReading() const { return data() + size(); }
  char* BeginWriting() { return data(); }
  char* EndWriting() { return data() + size(); }
  char First() const { return front(); }
  char Last() const { return back(); }
  char CharAt(size_t i) const { return (*this)[i]; }

  void Truncate(size_t aNewLen = 0) {
    mIsVoid = false;
    resize(aNewLen);
  }
  void SetLength(size_t aNewLen) {
    mIsVoid = false;
    resize(aNewLen);
  }
  bool SetLength(size_t aNewLen, const mozilla::fallible_t&) {
    mIsVoid = false;
    try {
      resize(aNewLen);
      return true;
    } catch (...) {
      return false;
    }
  }
  void SetCapacity(size_t n) { reserve(n); }
  bool SetCapacity(size_t n, const mozilla::fallible_t&) {
    try {
      reserve(n);
      return true;
    } catch (...) {
      return false;
    }
  }
  size_t Capacity() const { return capacity(); }

  void Assign(const nsCString& s) {
    mIsVoid = s.mIsVoid;
    std::string::assign(s);
  }
  void Assign(const char* s) {
    mIsVoid = false;
    if (s)
      std::string::assign(s);
    else
      clear();
  }
  void Assign(const char* s, size_t n) {
    mIsVoid = false;
    if (s)
      std::string::assign(s, n);
    else
      clear();
  }
  void Assign(char c) {
    mIsVoid = false;
    std::string::assign(1, c);
  }
  bool Assign(const char* s, size_t n, const mozilla::fallible_t&) {
    Assign(s, n);
    return true;
  }
  void AssignLiteral(const char* s) { Assign(s); }
  void AssignASCII(const char* s) { Assign(s); }
  void AssignASCII(const char* s, size_t n) { Assign(s, n); }
  void Rebind(const char* s, size_t n) { Assign(s, n); }
  void Rebind(const char* a, const char* b) { Assign(a, size_t(b - a)); }
  void Rebind(const nsCString& s, size_t pos) {
    Assign(pos < s.size() ? s.data() + pos : "", pos < s.size() ? s.size() - pos : 0);
  }

  void Append(const nsCString& s) {
    mIsVoid = false;
    append(s);
  }
  void Append(const char* s) {
    mIsVoid = false;
    if (s) append(s);
  }
  void Append(const char* s, size_t n) {
    mIsVoid = false;
    if (s && n) append(s, n);
  }
  void Append(char c) {
    mIsVoid = false;
    push_back(c);
  }
  bool Append(const char* s, size_t n, const mozilla::fallible_t&) {
    Append(s, n);
    return true;
  }
  void AppendLiteral(const char* s) { Append(s); }
  void AppendASCII(const char* s) { Append(s); }
  void AppendASCII(const char* s, size_t n) { Append(s, n); }
  void AppendInt(int32_t v, int base = 10) {
    char buf[32];
    if (base == 16)
      std::snprintf(buf, sizeof(buf), "%x", v);
    else
      std::snprintf(buf, sizeof(buf), "%d", v);
    Append(buf);
  }
  void AppendInt(uint32_t v, int base = 10) {
    char buf[32];
    if (base == 16)
      std::snprintf(buf, sizeof(buf), "%x", v);
    else
      std::snprintf(buf, sizeof(buf), "%u", v);
    Append(buf);
  }
  void AppendInt(int64_t v) { Append(std::to_string(v)); }
  void AppendInt(uint64_t v) { Append(std::to_string(v)); }
  void AppendPrintf(const char* fmt, ...) {
    va_list ap, ap2;
    va_start(ap, fmt);
    va_copy(ap2, ap);
    int n = std::vsnprintf(nullptr, 0, fmt, ap);
    va_end(ap);
    if (n > 0) {
      size_t old = size();
      resize(old + n);
      std::vsnprintf(data() + old, n + 1, fmt, ap2);
    }
    va_end(ap2);
  }

  void Insert(const nsCString& s, size_t pos) { insert(pos, s); }
  void Insert(char c, size_t pos) { insert(pos, 1, c); }
  void Cut(size_t pos, size_t len) { erase(pos, len); }
  void Replace(size_t pos, size_t len, const nsCString& s) {
    std::string::replace(pos, len, s);
  }
  void ReplaceChar(char from, char to) {
    for (char& c : *this)
      if (c == from) c = to;
  }
  void ReplaceSubstring(const char* from, const char* to) {
    if (!from || !*from) return;
    std::string_view fv(from);
    std::string_view tv(to ? to : "");
    size_t pos = 0;
    while ((pos = find(fv, pos)) != npos) {
      std::string::replace(pos, fv.size(), tv);
      pos += tv.size();
    }
  }

  bool Equals(std::string_view s) const { return compare(s) == 0; }
  bool Equals(const nsCString& s) const { return compare(s) == 0; }
  bool Equals(const char* s) const { return s && compare(s) == 0; }
  bool EqualsLiteral(const char* s) const { return Equals(s); }
  bool EqualsASCII(const char* s) const { return Equals(s); }
  bool LowerCaseEqualsASCII(std::string_view ascii) const {
    if (size() != ascii.size()) return false;
    for (size_t i = 0; i < size(); ++i) {
      char a = (*this)[i];
      if (a >= 'A' && a <= 'Z') a += 32;
      if (a != ascii[i]) return false;
    }
    return true;
  }
  bool LowerCaseEqualsLiteral(const char* s) const {
    return LowerCaseEqualsASCII(s);
  }
  bool LowerCaseEquals(const nsCString& o) const {
    if (size() != o.size()) return false;
    for (size_t i = 0; i < size(); ++i) {
      char a = (*this)[i], b = o[i];
      if (a >= 'A' && a <= 'Z') a += 32;
      if (b >= 'A' && b <= 'Z') b += 32;
      if (a != b) return false;
    }
    return true;
  }
  bool EqualsIgnoreCase(const nsCString& o) const { return LowerCaseEquals(o); }
  bool EqualsIgnoreCase(const char* s) const {
    return s && LowerCaseEquals(nsCString(s));
  }
  bool StringBeginsWith(std::string_view p) const {
    return size() >= p.size() && compare(0, p.size(), p) == 0;
  }
  bool StringEndsWith(std::string_view s) const {
    return size() >= s.size() && compare(size() - s.size(), s.size(), s) == 0;
  }

  int32_t Find(const char* s, size_t start = 0) const {
    auto p = find(s, start);
    return p == npos ? kNotFound : static_cast<int32_t>(p);
  }
  int32_t Find(const nsCString& s, size_t start = 0) const {
    auto p = find(s, start);
    return p == npos ? kNotFound : static_cast<int32_t>(p);
  }
  int32_t FindChar(char c, size_t start = 0) const {
    auto p = find(c, start);
    return p == npos ? kNotFound : static_cast<int32_t>(p);
  }
  int32_t RFindChar(char c, int32_t offset = -1) const {
    auto p = offset < 0 ? rfind(c) : rfind(c, static_cast<size_t>(offset));
    return p == npos ? kNotFound : static_cast<int32_t>(p);
  }
  int32_t FindCharInSet(const char* set, size_t start = 0) const {
    auto p = find_first_of(set, start);
    return p == npos ? kNotFound : static_cast<int32_t>(p);
  }
  void Trim(const char* set, bool leading = true, bool trailing = true,
            bool /*ignoreQuotes*/ = false) {
    if (empty()) return;
    size_t a = leading ? find_first_not_of(set) : 0;
    if (a == npos) {
      clear();
      return;
    }
    size_t b = trailing ? find_last_not_of(set) : size() - 1;
    *this = substr(a, b - a + 1);
  }
  void Adopt(char* p) {
    if (p) {
      Assign(p);
      std::free(p);
    } else {
      clear();
      mIsVoid = true;
    }
  }
  void StripWhitespace() {
    erase(std::remove_if(begin(), end(),
                         [](char c) {
                           return c == ' ' || c == '\t' || c == '\r' ||
                                  c == '\n' || c == '\f';
                         }),
          end());
  }
  void StripChars(const char* set) {
    erase(std::remove_if(begin(), end(),
                         [set](char c) { return std::strchr(set, c) != nullptr; }),
          end());
  }
  int32_t ToInteger(nsresult* aRv, uint32_t aRadix = 10) const {
    int32_t val = 0;
    auto [p, ec] = std::from_chars(data(), data() + size(), val, int(aRadix));
    if (ec != std::errc{} || p != data() + size()) {
      if (aRv) *aRv = NS_ERROR_FAILURE;
      return 0;
    }
    if (aRv) *aRv = NS_OK;
    return val;
  }
  int64_t ToInteger64(nsresult* aRv, uint32_t aRadix = 10) const {
    int64_t val = 0;
    auto [p, ec] = std::from_chars(data(), data() + size(), val, int(aRadix));
    if (ec != std::errc{} || p != data() + size()) {
      if (aRv) *aRv = NS_ERROR_FAILURE;
      return 0;
    }
    if (aRv) *aRv = NS_OK;
    return val;
  }
  std::vector<nsCString> Split(char delim) const {
    std::vector<nsCString> out;
    size_t start = 0;
    for (;;) {
      auto pos = find(delim, start);
      if (pos == npos) {
        out.emplace_back(substr(start));
        break;
      }
      out.emplace_back(substr(start, pos - start));
      start = pos + 1;
    }
    return out;
  }
  size_t SizeOfExcludingThisIfUnshared(mozilla::MallocSizeOf) const { return 0; }
  size_t SizeOfIncludingThisIfUnshared(mozilla::MallocSizeOf) const { return 0; }

  struct BulkWriteHandle {
    nsCString* str;
    mozilla::Span<char> AsSpan() { return {str->data(), str->size()}; }
    char* Elements() { return str->data(); }
    void Finish(size_t aLen, bool /*aAllowShrinking*/ = true) {
      str->resize(aLen);
    }
  };
  mozilla::Result<BulkWriteHandle, nsresult> BulkWrite(
      size_t aCapacity, size_t aPrefixToPreserve, bool /*aAllowShrinking*/) {
    resize(aCapacity);
    return BulkWriteHandle{this};
  }

  using const_iterator = std::string::const_iterator;
  using iterator = std::string::iterator;
  const_iterator BeginReading(const_iterator& it) const { return it = begin(); }
  const_iterator EndReading(const_iterator& it) const { return it = end(); }

 private:
  bool mIsVoid = false;
};

using nsACString = nsCString;
using nsAutoCString = nsCString;
using nsAutoCStringN_64 = nsCString;
template <size_t N>
using nsAutoCStringN = nsCString;
using nsDependentCString = nsCString;
using nsDependentCSubstring = nsCString;

class nsLiteralCString {
 public:
  template <size_t N>
  constexpr nsLiteralCString(const char (&aStr)[N]) : mData(aStr), mLen(N - 1) {}
  constexpr nsLiteralCString(const char* aData, size_t aLen)
      : mData(aData), mLen(aLen) {}
  explicit nsLiteralCString(const nsCString& s) : mData(s.data()), mLen(s.size()) {}
  constexpr const char* get() const { return mData; }
  constexpr const char* Data() const { return mData; }
  constexpr const char* BeginReading() const { return mData; }
  constexpr const char* EndReading() const { return mData + mLen; }
  constexpr uint32_t Length() const { return static_cast<uint32_t>(mLen); }
  constexpr bool IsEmpty() const { return mLen == 0; }
  operator nsCString() const { return nsCString(mData, mLen); }
  bool Equals(const nsCString& o) const {
    return o.size() == mLen && std::memcmp(o.data(), mData, mLen) == 0;
  }
  bool EqualsIgnoreCase(const nsCString& o) const {
    return nsCString(mData, mLen).EqualsIgnoreCase(o);
  }
  bool EqualsIgnoreCase(const char* s) const {
    return nsCString(mData, mLen).EqualsIgnoreCase(s);
  }
 private:
  const char* mData;
  size_t mLen;
};

inline bool operator==(const nsCString& a, const nsLiteralCString& b) {
  return b.Equals(a);
}
inline bool operator==(const nsLiteralCString& a, const nsLiteralCString& b) {
  return a.Length() == b.Length() &&
         std::memcmp(a.Data(), b.Data(), a.Length()) == 0;
}

class nsString : public std::u16string {
 public:
  using char_type = char16_t;
  using std::u16string::u16string;
  nsString() = default;
  nsString(const std::u16string& s) : std::u16string(s) {}
  nsString(std::u16string&& s) : std::u16string(std::move(s)) {}
  nsString(const char16_t* s, size_t n)
      : std::u16string(s ? s : u"", s ? n : 0) {}

  uint32_t Length() const { return static_cast<uint32_t>(size()); }
  bool IsEmpty() const { return empty(); }
  bool IsVoid() const { return mIsVoid; }
  void SetIsVoid(bool v) {
    mIsVoid = v;
    if (v) clear();
  }
  const char16_t* get() const { return c_str(); }
  const char16_t* Data() const { return data(); }
  const char16_t* BeginReading() const { return data(); }
  const char16_t* EndReading() const { return data() + size(); }
  char16_t* BeginWriting() { return data(); }
  void Truncate(size_t n = 0) {
    mIsVoid = false;
    resize(n);
  }
  void Assign(const nsString& s) {
    mIsVoid = s.mIsVoid;
    std::u16string::assign(s);
  }
  void Assign(const char16_t* s) {
    mIsVoid = false;
    if (s) std::u16string::assign(s); else clear();
  }
  void Assign(const char16_t* s, size_t n) {
    mIsVoid = false;
    if (s) std::u16string::assign(s, n); else clear();
  }
  void AssignASCII(const char* s) {
    mIsVoid = false;
    clear();
    if (s) while (*s) push_back(static_cast<unsigned char>(*s++));
  }
  void Append(char16_t c) { mIsVoid = false; push_back(c); }
  void Append(const nsString& s) { mIsVoid = false; append(s); }
  void AppendASCII(const char* s) {
    mIsVoid = false;
    if (s) while (*s) push_back(static_cast<unsigned char>(*s++));
  }
  bool LowerCaseEqualsASCII(std::string_view ascii) const {
    if (size() != ascii.size()) return false;
    for (size_t i = 0; i < size(); ++i) {
      char16_t a = (*this)[i];
      if (a >= 'A' && a <= 'Z') a += 32;
      if (a != static_cast<unsigned char>(ascii[i])) return false;
    }
    return true;
  }
  bool LowerCaseEqualsLiteral(const char* s) const {
    return LowerCaseEqualsASCII(s);
  }
  void StripWhitespace() {
    erase(std::remove_if(begin(), end(),
                         [](char16_t c) {
                           return c == ' ' || c == '\t' || c == '\r' ||
                                  c == '\n' || c == '\f';
                         }),
          end());
  }
  void CompressWhitespace() {
    size_t n = 0;
    bool space = false;
    for (auto c : *this) {
      if (c == ' ' || c == '\t' || c == '\r' || c == '\n' || c == '\f') {
        space = n != 0;
        continue;
      }
      if (space) (*this)[n++] = ' ';
      (*this)[n++] = c;
      space = false;
    }
    resize(n);
  }
  void Trim(const char* set) {
    if (empty()) return;
    auto inSet = [set](char16_t c) {
      return c < 128 && std::strchr(set, static_cast<char>(c)) != nullptr;
    };
    size_t a = 0;
    while (a < size() && inSet((*this)[a])) ++a;
    if (a == size()) { clear(); return; }
    size_t b = size() - 1;
    while (b > a && inSet((*this)[b])) --b;
    *this = substr(a, b - a + 1);
  }
 private:
  bool mIsVoid = false;
};

using nsAString = nsString;
using nsAutoString = nsString;
using nsDependentString = nsString;
using nsDependentSubstring = nsString;
using nsLiteralString = nsString;

struct nsCStringGetterCopies {
  nsCString& mStr;
  char* mBuf = nullptr;
  explicit nsCStringGetterCopies(nsCString& s) : mStr(s) {}
  ~nsCStringGetterCopies() { mStr.Adopt(mBuf); }
  operator char**() { return &mBuf; }
};
inline nsCStringGetterCopies getter_Copies(nsCString& s) {
  return nsCStringGetterCopies(s);
}

inline constexpr nsLiteralCString operator""_ns(const char* s, size_t n) {
  return nsLiteralCString(s, n);
}
inline nsString operator""_ns(const char16_t* s, size_t n) { return nsString(s, n); }

inline const nsCString& EmptyCString() {
  static const nsCString kEmpty;
  return kEmpty;
}
inline const nsString& EmptyString() {
  static const nsString kEmpty;
  return kEmpty;
}
inline nsCString VoidCString() {
  nsCString s;
  s.SetIsVoid(true);
  return s;
}

inline nsCString Substring(const nsCString& s, size_t pos, size_t len = std::string::npos) {
  if (pos >= s.size()) return {};
  return s.substr(pos, len);
}
inline nsCString Substring(const char* a, const char* b) {
  return (a && b && b >= a) ? nsCString(a, size_t(b - a)) : nsCString();
}
inline nsCString Substring(const char* a, size_t len) {
  return a ? nsCString(a, len) : nsCString();
}
inline nsCString StringHead(const nsCString& s, size_t n) {
  return s.substr(0, std::min(n, s.size()));
}
inline nsCString StringTail(const nsCString& s, size_t n) {
  return n >= s.size() ? s : nsCString(s.substr(s.size() - n));
}
inline bool StringBeginsWith(const nsCString& s, const nsCString& p) {
  return s.StringBeginsWith(p);
}
struct nsCaseInsensitiveCStringComparator_t {};
inline constexpr nsCaseInsensitiveCStringComparator_t nsCaseInsensitiveCStringComparator{};
inline bool StringBeginsWith(const nsCString& s, const nsCString& p,
                             nsCaseInsensitiveCStringComparator_t) {
  if (s.size() < p.size()) return false;
  return nsCString(s.data(), p.size()).LowerCaseEquals(p);
}
inline bool StringEndsWith(const nsCString& s, const nsCString& p,
                           nsCaseInsensitiveCStringComparator_t) {
  if (s.size() < p.size()) return false;
  return nsCString(s.data() + s.size() - p.size(), p.size()).LowerCaseEquals(p);
}
inline bool StringEndsWith(const nsCString& s, const nsCString& p) {
  return s.StringEndsWith(p);
}
inline void ToLowerCase(nsCString& s) {
  for (char& c : s)
    if (c >= 'A' && c <= 'Z') c = static_cast<char>(c + 32);
}
inline void ToLowerCase(const nsCString& src, nsCString& dst) {
  dst = src;
  ToLowerCase(dst);
}
inline void ToUpperCase(nsCString& s) {
  for (char& c : s)
    if (c >= 'a' && c <= 'z') c = static_cast<char>(c - 32);
}
inline nsCString PromiseFlatCString(const nsACString& s) { return s; }
inline nsString PromiseFlatString(const nsAString& s) { return s; }

inline nsCString NS_ConvertUTF16toUTF8(const nsAString& s) {
  nsCString out;
  out.reserve(s.size());
  for (char16_t c : s) {
    if (c < 0x80) {
      out.push_back(static_cast<char>(c));
    } else if (c < 0x800) {
      out.push_back(static_cast<char>(0xC0 | (c >> 6)));
      out.push_back(static_cast<char>(0x80 | (c & 0x3F)));
    } else {
      out.push_back(static_cast<char>(0xE0 | (c >> 12)));
      out.push_back(static_cast<char>(0x80 | ((c >> 6) & 0x3F)));
      out.push_back(static_cast<char>(0x80 | (c & 0x3F)));
    }
  }
  return out;
}
inline nsCString NS_ConvertUTF16toUTF8(const char16_t* s) {
  return s ? NS_ConvertUTF16toUTF8(nsString(s)) : nsCString();
}
inline nsString NS_ConvertUTF8toUTF16(const nsACString& s) {
  nsString out;
  out.reserve(s.size());
  for (unsigned char c : s) out.push_back(static_cast<char16_t>(c));
  return out;
}
inline void CopyUTF8toUTF16(const nsACString& src, nsAString& dst) {
  dst = NS_ConvertUTF8toUTF16(src);
}
inline void CopyUTF16toUTF8(const nsAString& src, nsACString& dst) {
  dst = NS_ConvertUTF16toUTF8(src);
}
inline void CopyASCIItoUTF16(const nsACString& src, nsAString& dst) {
  dst = NS_ConvertUTF8toUTF16(src);
}
inline void AppendASCIItoUTF16(const nsACString& src, nsAString& dst) {
  dst.append(NS_ConvertUTF8toUTF16(src));
}
inline bool IsAscii(const nsACString& s) {
  for (unsigned char c : s)
    if (c > 0x7F) return false;
  return true;
}

class nsPrintfCString : public nsCString {
 public:
  explicit nsPrintfCString(const char* fmt, ...) {
    va_list ap, ap2;
    va_start(ap, fmt);
    va_copy(ap2, ap);
    int n = std::vsnprintf(nullptr, 0, fmt, ap);
    va_end(ap);
    if (n > 0) {
      resize(n);
      std::vsnprintf(data(), n + 1, fmt, ap2);
    }
    va_end(ap2);
  }
};

namespace std {
template <>
struct hash<nsCString> {
  size_t operator()(const nsCString& s) const noexcept {
    return std::hash<std::string_view>{}(std::string_view(s.data(), s.size()));
  }
};
template <>
struct hash<nsString> {
  size_t operator()(const nsString& s) const noexcept {
    return std::hash<std::u16string_view>{}(
        std::u16string_view(s.data(), s.size()));
  }
};
}  // namespace std
