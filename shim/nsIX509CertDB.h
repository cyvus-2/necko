#pragma once
#include "nsISupports.h"
class nsIX509CertDB : public nsISupports {};
class nsIX509Cert : public nsISupports {};
class nsINSSComponent : public nsISupports {
 public:
  virtual nsresult IsCertTestBuiltInRoot(const nsTArray<uint8_t>&, bool* out) {
    *out = false;
    return NS_OK;
  }
  virtual nsresult IssuerMatchesMitmCanary(const char*) { return NS_ERROR_FAILURE; }
};
inline nsresult BlockUntilLoadableCertsLoaded() { return NS_OK; }
bool EnsureNSSInitializedChromeOrContent();
