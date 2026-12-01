#pragma once
#include <cstdint>
#include <sslt.h>
#include "nsISupports.h"
#include "nsString.h"
#include "nsTArray.h"

#define NS_ITLSSOCKETCONTROL_IID \
  {0x418265c8, 0x654e, 0x4fbb, {0xba, 0x62, 0x4e, 0xed, 0x27, 0xde, 0x1f, 0x03}}

class nsITLSSocketControl : public nsISupports {
 public:
  NS_INLINE_DECL_STATIC_IID(NS_ITLSSOCKETCONTROL_IID)
  enum : int16_t {
    TLS_VERSION_1_2 = 0x0303,
    TLS_VERSION_1_3 = 0x0304,
    SSL_MAC_UNKNOWN = -1,
    SSL_MAC_AEAD = 6,
  };
  virtual int16_t GetSSLVersionOffered() { return TLS_VERSION_1_3; }
  virtual int16_t GetSSLVersionUsed() { return TLS_VERSION_1_3; }
  virtual uint16_t GetKEAUsed() { return ssl_kea_ecdh; }
  virtual uint32_t GetKEAKeyBits() { return 256; }
  virtual int16_t GetMACAlgorithmUsed() { return SSL_MAC_AEAD; }
  virtual nsresult GetNegotiatedNPN(nsACString& aOut) { aOut = "h2"_ns; return NS_OK; }
  virtual nsresult SetNPNList(nsTArray<nsCString>&) { return NS_OK; }
  virtual nsresult JoinConnection(const nsACString&, const nsACString&, int32_t, bool* aOut) { *aOut = false; return NS_OK; }
  virtual nsresult TestJoinConnection(const nsACString&, const nsACString&, int32_t, bool* aOut) { *aOut = false; return NS_OK; }
  virtual nsresult IsAcceptableForHost(const nsACString&, bool* aOut) { *aOut = true; return NS_OK; }
  virtual nsresult GetKEAUsed(int16_t* aOut) { *aOut = 0; return NS_OK; }
  virtual nsresult GetKEAKeyBits(uint32_t* aOut) { *aOut = 256; return NS_OK; }
  virtual nsresult GetSymmetricCipherUsed(int16_t* aOut) { *aOut = 0; return NS_OK; }
  virtual nsresult GetProviderFlags(uint32_t* aOut) { *aOut = 0; return NS_OK; }
  virtual nsresult GetProviderTlsFlags(uint32_t* aOut) { *aOut = 0; return NS_OK; }
  virtual nsresult ProxyStartSSL() { return NS_OK; }
  virtual nsresult StartTLS() { return NS_OK; }
  virtual nsresult AsyncConnectWithClientCert(const nsACString&) { return NS_OK; }
  virtual nsresult DriveHandshake() { return NS_OK; }
  virtual bool GetBypassAuthentication() { return false; }
  virtual nsresult GetFailedVerification(bool* aOut) { *aOut = false; return NS_OK; }
  virtual nsresult GetEchConfigUsed(bool* aOut) { *aOut = false; return NS_OK; }
  virtual nsresult SetEchConfig(const nsACString&) { return NS_OK; }
  virtual nsresult GetRetryEchConfig(nsACString& aOut) { aOut.Truncate(); return NS_OK; }
};
