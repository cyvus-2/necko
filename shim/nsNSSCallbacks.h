#pragma once
#include "mozilla/OriginAttributes.h"
#include "mozilla/TimeStamp.h"
#include "mozilla/Vector.h"
#include "mozpkix/Result.h"
#include "nsISupports.h"
#include "nsString.h"
#include "nsTArray.h"
namespace mozilla::psm {
struct AutoSearchingForCertificates {
  AutoSearchingForCertificates() = default;
  ~AutoSearchingForCertificates() = default;
};
inline mozilla::pkix::Result DoOCSPRequest(const nsCString&,
                                           const OriginAttributes&, uint8_t*,
                                           size_t, TimeDuration,
                                           mozilla::Vector<uint8_t>&) {
  return mozilla::pkix::Result::ERROR_OCSP_SERVER_ERROR;
}
}  // namespace mozilla::psm
