#pragma once
#include <prio.h>
#include <ssl.h>
#include "nsISocketTransport.h"
#include "nsITLSSocketControl.h"
#include "nsString.h"
#include "nsTArray.h"

class NSSSocketControl;

class nsSSLIOLayerHelpers {
 public:
  static void GlobalInit() {}
  static void GlobalCleanup() {}
};

namespace mozilla::psm {
// Exposes Firefox 160.0.1's official nsSSLIOLayerSetOptions for standalone use.
nsresult ApplyOfficialSSLOptions(PRFileDesc* fd, bool forSTARTTLS,
                                 bool haveProxy, const char* host,
                                 int32_t port, NSSSocketControl* infoObject);
}  // namespace mozilla::psm
