#pragma once
#include <prenv.h>
#include "nsIX509CertDB.h"
#include "nsString.h"
inline constexpr nsLiteralCString kRootModuleName("NSS Internal PKCS #11 Module");
inline constexpr nsLiteralCString kIPCClientCertsModuleName("IPC Client Certs");
inline constexpr nsLiteralCString kOSClientCertsModuleName("OS Client Certs");
inline constexpr nsLiteralCString kRemoteCertsModuleName("Remote Certs");
namespace mozilla::psm {
inline void CollectThirdPartyPKCS11ModuleTelemetry(bool) {}
struct PKCS11ModuleDB {
  static bool UtilityProcessEnabled() { return false; }
};
}  // namespace mozilla::psm
using mozilla::psm::PKCS11ModuleDB;
using mozilla::psm::CollectThirdPartyPKCS11ModuleTelemetry;
