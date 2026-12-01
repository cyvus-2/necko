#pragma once
#include <cstdint>
#include <ssl.h>
#include <sslproto.h>
#include "nsString.h"

enum class EchExtensionStatus {
  kNotPresent = 0,
  kGREASE = 1,
  kReal = 2,
};

constexpr uint32_t kTLSProviderFlagMaxVersion10 = 1;
constexpr uint32_t kTLSProviderFlagMaxVersion11 = 2;
constexpr uint32_t kTLSProviderFlagMaxVersion12 = 3;
constexpr uint32_t kTLSProviderFlagMaxVersion13 = 4;

inline uint32_t getTLSProviderFlagMaxVersion(uint32_t flags) {
  return flags & 0x7;
}

class NSSSocketControl {
 public:
  uint32_t mProviderFlags = 0;
  uint32_t mProviderTlsFlags = 0;
  nsCString mPeerId;
  SSLVersionRange mVersionRange{SSL_LIBRARY_VERSION_TLS_1_2,
                                SSL_LIBRARY_VERSION_TLS_1_3};
  EchExtensionStatus mEchStatus = EchExtensionStatus::kNotPresent;

  uint32_t GetProviderFlags() const { return mProviderFlags; }
  uint32_t GetProviderTlsFlags() const { return mProviderTlsFlags; }
  void AdjustForTLSIntolerance(SSLVersionRange&) {}
  void SetTLSVersionRange(SSLVersionRange r) { mVersionRange = r; }
  void UpdateEchExtensionStatus(EchExtensionStatus s) { mEchStatus = s; }
  void GetPeerId(nsACString& aOut) const { aOut = mPeerId; }
};
