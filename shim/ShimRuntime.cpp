// Minimal runtime definitions for Gecko/XPCOM base interfaces used by the
// unmodified official Firefox 160.0.1 C++ sources compiled in standalone mode.
#include <atomic>
#include <cstring>
#include <pkcs11t.h>

#include "CertVerifier.h"
#include "Http2Session.h"
#include "NSSCertDBTrustDomain.h"
#include "PublicKeyPinningService.h"
#include "nsAHttpConnection.h"
#include "nsAHttpTransaction.h"
#include "nsHttpConnection.h"
#include "nsHttpTransaction.h"
#include "nsICertStorage.h"
#include "nsIX509CertDB.h"
#include "nsNSSComponent.h"
#include "nsNetCID.h"
#include "nsServiceManagerUtils.h"
#include "nsThreadUtils.h"

namespace {
std::atomic<bool> gNssInitialized{false};
}

bool EnsureNSSInitializedChromeOrContent() {
  return gNssInitialized.load(std::memory_order_acquire);
}

namespace mozilla::psm {
void MarkNSSInitialized(bool v) {
  gNssInitialized.store(v, std::memory_order_release);
}
}  // namespace mozilla::psm

// EnterpriseCert methods (standalone build has no OS enterprise root loader).
mozilla::pkix::Result EnterpriseCert::GetInput(mozilla::pkix::Input&) const {
  return mozilla::pkix::Result::ERROR_BAD_DER;
}
bool EnterpriseCert::GetIsRoot() const { return false; }

// Built-in Firefox XUL PKCS#11 modules are not linked (we load nssckbi via
// official mozilla::psm::LoadLoadableRoots).
extern "C" {
CK_RV IPCCC_GetFunctionList(CK_FUNCTION_LIST_PTR_PTR) {
  return CKR_FUNCTION_NOT_SUPPORTED;
}
CK_RV OSClientCerts_C_GetFunctionList(CK_FUNCTION_LIST_PTR_PTR) {
  return CKR_FUNCTION_NOT_SUPPORTED;
}
CK_RV TRUST_ANCHORS_GetFunctionList(CK_FUNCTION_LIST_PTR_PTR) {
  return CKR_FUNCTION_NOT_SUPPORTED;
}
}

namespace mozilla::psm {
nsresult PublicKeyPinningService::ChainHasValidPins(
    const nsTArray<Span<const uint8_t>>&, const char*, pkix::Time, bool,
    bool& aCertListValid, PinningTelemetryInfo*) {
  aCertListValid = true;
  return NS_OK;
}
}  // namespace mozilla::psm

namespace mozilla::net {
extern const char kProxyType_SOCKS[] = "socks";

NS_IMPL_ISUPPORTS0(nsAHttpConnection)
nsAHttpConnection::~nsAHttpConnection() = default;

NS_IMPL_ISUPPORTS_INHERITED0(HttpConnectionBase, nsAHttpConnection)
NS_IMPL_ISUPPORTS0(nsHttpTransaction)

bool nsAHttpTransaction::ResponseTimeoutEnabled() const { return false; }
PRIntervalTime nsAHttpTransaction::ResponseTimeout() {
  return PR_INTERVAL_NO_TIMEOUT;
}

void Http2Session::PrintDiagnostics(nsCString& log) {
  log.AppendLiteral("Http2Session");
}
}  // namespace mozilla::net

namespace mozilla::standalone {
namespace {
class StandaloneCertStorage final : public nsICertStorage {
 public:
  NS_INLINE_DECL_THREADSAFE_REFCOUNTING(StandaloneCertStorage)
  nsresult QueryInterface(REFNSIID, void**) override { return NS_NOINTERFACE; }
 private:
  ~StandaloneCertStorage() = default;
};

class StandaloneNSSComponent final : public nsINSSComponent {
 public:
  NS_INLINE_DECL_THREADSAFE_REFCOUNTING(StandaloneNSSComponent)
  nsresult QueryInterface(REFNSIID, void**) override { return NS_NOINTERFACE; }
 private:
  ~StandaloneNSSComponent() = default;
};
}  // namespace

nsISupports* GetServiceByContractID(const char* aContractId) {
  if (!aContractId) return nullptr;
  if (std::strcmp(aContractId, NS_SOCKETTRANSPORTSERVICE_CONTRACTID) == 0) {
    return NS_GetMainThread();
  }
  if (std::strcmp(aContractId, "@mozilla.org/psm;1") == 0) {
    static RefPtr<StandaloneNSSComponent> sNss = new StandaloneNSSComponent();
    return sNss.get();
  }
  return nullptr;
}

nsISupports* GetServiceByCID(const nsCID& aCid) {
  static const nsCID kCertStorageCid = NS_CERT_STORAGE_CID;
  if (std::memcmp(&aCid, &kCertStorageCid, sizeof(nsCID)) == 0) {
    static RefPtr<StandaloneCertStorage> sCertStorage =
        new StandaloneCertStorage();
    return sCertStorage.get();
  }
  return nullptr;
}
}  // namespace mozilla::standalone
