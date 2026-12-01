#pragma once
#include <ssl.h>
#include "CertVerifier.h"
#include "mozilla/Logging.h"
#include "nsIX509CertDB.h"

inline mozilla::LazyLogModule gPIPNSSLog("pipnss");
bool EnsureNSSInitializedChromeOrContent();

namespace mozilla::psm {
inline nsresult GetEnterpriseRoots(nsTArray<EnterpriseCert>&) { return NS_OK; }
CertVerifier::CertificateTransparencyMode GetCertificateTransparencyMode();
nsresult CommonInit();
nsresult InitializeCipherSuite();

class nsNSSComponent {
 public:
  static void FillTLSVersionRange(SSLVersionRange& rangeOut,
                                  uint32_t minFromPrefs,
                                  uint32_t maxFromPrefs,
                                  SSLVersionRange defaults);
  static nsresult SetEnabledTLSVersions();
};
}  // namespace mozilla::psm

using mozilla::psm::nsNSSComponent;
using mozilla::psm::GetCertificateTransparencyMode;
inline nsresult CheckForSmartCardChanges() { return NS_OK; }
