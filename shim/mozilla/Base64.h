#pragma once
#include <cstdint>
#include "nsString.h"
#include "nsError.h"

namespace mozilla {
inline nsresult Base64Decode(const nsACString& aIn, nsACString& aOut) {
  static const int8_t kDec[256] = {
      -1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,
      -1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,
      -1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,62,-1,-1,-1,63,
      52,53,54,55,56,57,58,59,60,61,-1,-1,-1,-2,-1,-1,
      -1, 0, 1, 2, 3, 4, 5, 6, 7, 8, 9,10,11,12,13,14,
      15,16,17,18,19,20,21,22,23,24,25,-1,-1,-1,-1,-1,
      -1,26,27,28,29,30,31,32,33,34,35,36,37,38,39,40,
      41,42,43,44,45,46,47,48,49,50,51,-1,-1,-1,-1,-1,
      -1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,
      -1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,
      -1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,
      -1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,
      -1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,
      -1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,
      -1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,
      -1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1};
  aOut.Truncate();
  uint32_t val = 0;
  int bits = -8;
  for (unsigned char c : aIn) {
    if (c == ' ' || c == '\t' || c == '\r' || c == '\n') continue;
    if (c == '=') break;
    int8_t d = kDec[c];
    if (d < 0) return NS_ERROR_FAILURE;
    val = (val << 6) | uint32_t(d);
    bits += 6;
    if (bits >= 0) {
      aOut.Append(char((val >> bits) & 0xFF));
      bits -= 8;
    }
  }
  return NS_OK;
}
inline nsresult Base64Encode(const nsACString& aIn, nsACString& aOut) {
  static constexpr char kEnc[] =
      "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
  aOut.Truncate();
  size_t i = 0, n = aIn.size();
  while (i + 3 <= n) {
    uint32_t v = (uint8_t(aIn[i]) << 16) | (uint8_t(aIn[i + 1]) << 8) | uint8_t(aIn[i + 2]);
    aOut.Append(kEnc[(v >> 18) & 63]);
    aOut.Append(kEnc[(v >> 12) & 63]);
    aOut.Append(kEnc[(v >> 6) & 63]);
    aOut.Append(kEnc[v & 63]);
    i += 3;
  }
  if (i < n) {
    uint32_t v = uint8_t(aIn[i]) << 16;
    if (i + 1 < n) v |= uint8_t(aIn[i + 1]) << 8;
    aOut.Append(kEnc[(v >> 18) & 63]);
    aOut.Append(kEnc[(v >> 12) & 63]);
    aOut.Append(i + 1 < n ? kEnc[(v >> 6) & 63] : '=');
    aOut.Append('=');
  }
  return NS_OK;
}
}  // namespace mozilla
