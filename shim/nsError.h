#pragma once
#include <cstdint>
#include "ErrorList.h"

#define NS_ERROR_SEVERITY_SUCCESS 0
#define NS_ERROR_SEVERITY_ERROR 1
#define NS_ERROR_MODULE_BASE 2
#define NS_ERROR_MODULE_NETWORK 6
#define NS_ERROR_MODULE_SECURITY 21
#define NS_ERROR_MODULE_BASE_OFFSET 0x45

constexpr inline bool NS_FAILED(nsresult rv) {
  return (static_cast<uint32_t>(rv) & 0x80000000u) != 0;
}
constexpr inline bool NS_SUCCEEDED(nsresult rv) { return !NS_FAILED(rv); }

constexpr inline uint16_t NS_ERROR_GET_MODULE(nsresult rv) {
  return static_cast<uint16_t>(
      ((static_cast<uint32_t>(rv) >> 16) - NS_ERROR_MODULE_BASE_OFFSET) &
      0x1fff);
}
constexpr inline uint16_t NS_ERROR_GET_CODE(nsresult rv) {
  return static_cast<uint16_t>(static_cast<uint32_t>(rv) & 0xffffu);
}
constexpr inline nsresult NS_ERROR_GENERATE(uint32_t sev, uint32_t mod,
                                            uint32_t code) {
  return static_cast<nsresult>((sev << 31) |
                               ((mod + NS_ERROR_MODULE_BASE_OFFSET) << 16) |
                               (code & 0xffffu));
}
constexpr inline nsresult NS_ERROR_GENERATE_FAILURE(uint32_t mod,
                                                    uint32_t code) {
  return NS_ERROR_GENERATE(NS_ERROR_SEVERITY_ERROR, mod, code);
}

#define NS_ENSURE_SUCCESS(res, ret) \
  do {                              \
    nsresult __rv = (res);          \
    if (NS_FAILED(__rv)) return ret;\
  } while (0)
#define NS_ENSURE_SUCCESS_VOID(res) \
  do {                              \
    nsresult __rv = (res);          \
    if (NS_FAILED(__rv)) return;    \
  } while (0)
#define NS_ENSURE_TRUE(x, ret) \
  do {                         \
    if (!(x)) return ret;      \
  } while (0)
#define NS_ENSURE_TRUE_VOID(x) \
  do {                         \
    if (!(x)) return;          \
  } while (0)
#define NS_ENSURE_ARG(x) NS_ENSURE_TRUE(x, NS_ERROR_INVALID_ARG)
#define NS_ENSURE_ARG_POINTER(x) NS_ENSURE_TRUE(x, NS_ERROR_INVALID_POINTER)
#define NS_WARNING(...) ((void)0)
#define NS_ERROR(...) ((void)0)
#define NS_ASSERTION(cond, msg) ((void)0)
