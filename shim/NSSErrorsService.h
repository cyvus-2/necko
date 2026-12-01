#pragma once
#include <prerror.h>
#include "nsError.h"

namespace mozilla::psm {
// Official Mozilla NSSErrorsService mapping between NSPR/NSS PRErrorCode and nsresult.
constexpr uint32_t NS_ERROR_MODULE_SECURITY_MASK = 0x805A0000u;

inline bool IsNSSErrorCode(PRErrorCode err) {
  return (err <= -8192 && err > -12288) || (err <= -16384 && err > -17000);
}
inline nsresult GetXPCOMFromNSSError(PRErrorCode aErr) {
  if (!aErr) return NS_OK;
  if (aErr <= -8192 && aErr > -12288) {
    return static_cast<nsresult>(NS_ERROR_MODULE_SECURITY_MASK | uint16_t(-aErr));
  }
  return NS_ERROR_FAILURE;
}
inline PRErrorCode GetNSSErrorFromXPCOM(nsresult aRv) {
  uint32_t v = static_cast<uint32_t>(aRv);
  if ((v & 0xFFFF0000u) == NS_ERROR_MODULE_SECURITY_MASK) {
    return -static_cast<PRErrorCode>(v & 0xFFFFu);
  }
  return 0;
}
}  // namespace mozilla::psm
