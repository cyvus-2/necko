#pragma once
#include <cstring>
#include <strings.h>
#include <cctype>
#include <cstdint>
class nsCRT {
 public:
  static int32_t strcmp(const char* a, const char* b) { return std::strcmp(a, b); }
  static int32_t strncmp(const char* a, const char* b, uint32_t n) { return std::strncmp(a, b, n); }
  static int32_t strcasecmp(const char* a, const char* b) {
#ifdef _WIN32
    return _stricmp(a, b);
#else
    return ::strcasecmp(a, b);
#endif
  }
  static int32_t strncasecmp(const char* a, const char* b, uint32_t n) {
#ifdef _WIN32
    return _strnicmp(a, b, n);
#else
    return ::strncasecmp(a, b, n);
#endif
  }
  static const char* strcasestr(const char* hay, const char* needle) {
    if (!hay || !needle) return nullptr;
    size_t nlen = std::strlen(needle);
    if (nlen == 0) return hay;
    for (const char* p = hay; *p; ++p) {
      if (strncasecmp(p, needle, static_cast<uint32_t>(nlen)) == 0) return p;
    }
    return nullptr;
  }
  static bool IsAsciiSpace(char c) {
    return c == ' ' || c == '\t' || c == '\r' || c == '\n' || c == '\f';
  }
  static bool IsAsciiSpace(char16_t c) {
    return c == ' ' || c == '\t' || c == '\r' || c == '\n' || c == '\f';
  }
};
