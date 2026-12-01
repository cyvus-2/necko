#pragma once
#include <cstdint>
#include "nsISupports.h"
#include "nsString.h"
#include "nsTArray.h"
#include "nsIInputStream.h"
#include "nsINetAddr.h"
#include "nsIRequest.h"
#include "nsITRRSkipReason.h"
#include "mozilla/OriginAttributes.h"
#include "mozilla/net/DNS.h"

struct JSContext;
namespace JS {
struct Value {};
template <typename T> struct Handle {};
template <typename T> struct MutableHandle {};
}  // namespace JS

class nsIInterfaceRequestor;
class nsIEventTarget;
class nsITransportEventSink : public nsISupports {};

#define NS_ITRANSPORT_IID \
  {0x2a8c6334, 0xa5e6, 0x4ec3, {0x98, 0x65, 0x12, 0x56, 0x54, 0x14, 0x46, 0xfb}}
#define NS_ISOCKETTRANSPORT_IID \
  {0x79221831, 0x85e2, 0x43a8, {0x81, 0x52, 0x05, 0xd7, 0x7d, 0x6f, 0xde, 0x31}}

class nsITransport : public nsISupports {
 public:
  NS_INLINE_DECL_STATIC_IID(NS_ITRANSPORT_IID)
  enum : uint32_t {
    OPEN_BLOCKING = 1 << 0,
    OPEN_UNBUFFERED = 1 << 1,
  };
  virtual nsresult OpenInputStream(uint32_t, uint32_t, uint32_t, nsIInputStream**) { return NS_ERROR_NOT_IMPLEMENTED; }
  virtual nsresult OpenOutputStream(uint32_t, uint32_t, uint32_t, nsIOutputStream**) { return NS_ERROR_NOT_IMPLEMENTED; }
  virtual nsresult Close(nsresult) { return NS_OK; }
  virtual nsresult SetEventSink(nsITransportEventSink*, nsIEventTarget*) { return NS_OK; }
};

class nsISocketTransport : public nsITransport {
 public:
  NS_INLINE_DECL_STATIC_IID(NS_ISOCKETTRANSPORT_IID)
  enum : uint32_t {
    TIMEOUT_CONNECT = 0,
    TIMEOUT_READ_WRITE = 1,
  };
  virtual nsresult GetHost(nsACString& aOut) { aOut.Truncate(); return NS_OK; }
  virtual nsresult GetPort(int32_t* aOut) { *aOut = 0; return NS_OK; }
  virtual nsresult GetOriginAttributes(mozilla::OriginAttributes*) { return NS_OK; }
  virtual nsresult SetOriginAttributes(const mozilla::OriginAttributes&) { return NS_OK; }
  virtual nsresult GetScriptableOriginAttributes(JSContext*, JS::MutableHandle<JS::Value>) { return NS_OK; }
  virtual nsresult SetScriptableOriginAttributes(JSContext*, JS::Handle<JS::Value>) { return NS_OK; }
  virtual nsresult GetPeerAddr(mozilla::net::NetAddr*) { return NS_ERROR_NOT_AVAILABLE; }
  virtual nsresult GetSelfAddr(mozilla::net::NetAddr*) { return NS_ERROR_NOT_AVAILABLE; }
  virtual nsresult GetScriptablePeerAddr(nsINetAddr** aOut) { *aOut = nullptr; return NS_ERROR_NOT_AVAILABLE; }
  virtual nsresult GetScriptableSelfAddr(nsINetAddr** aOut) { *aOut = nullptr; return NS_ERROR_NOT_AVAILABLE; }
  virtual nsresult Bind(mozilla::net::NetAddr*) { return NS_ERROR_NOT_IMPLEMENTED; }
  virtual nsresult GetTlsSocketControl(class nsITLSSocketControl** aOut) { *aOut = nullptr; return NS_OK; }
  virtual nsresult GetSecurityCallbacks(nsIInterfaceRequestor** aOut) { *aOut = nullptr; return NS_OK; }
  virtual nsresult SetSecurityCallbacks(nsIInterfaceRequestor*) { return NS_OK; }
  virtual nsresult IsAlive(bool* aAlive) { *aAlive = true; return NS_OK; }
  virtual nsresult GetTimeout(uint32_t, uint32_t* aOut) { *aOut = 0; return NS_OK; }
  virtual nsresult SetTimeout(uint32_t, uint32_t) { return NS_OK; }
  virtual nsresult SetReuseAddrPort(bool) { return NS_OK; }
  virtual nsresult GetConnectionFlags(uint32_t* aOut) { *aOut = 0; return NS_OK; }
  virtual nsresult SetConnectionFlags(uint32_t) { return NS_OK; }
  virtual nsresult SetIsTRRConnection(bool) { return NS_OK; }
  virtual nsresult GetIsTRRConnection(bool* aOut) { *aOut = false; return NS_OK; }
  virtual nsresult SetTlsFlags(uint32_t) { return NS_OK; }
  virtual nsresult GetTlsFlags(uint32_t* aOut) { *aOut = 0; return NS_OK; }
  virtual nsresult GetRecvBufferSize(uint32_t* aOut) { *aOut = 0; return NS_OK; }
  virtual nsresult SetRecvBufferSize(uint32_t) { return NS_OK; }
  virtual nsresult GetSendBufferSize(uint32_t* aOut) { *aOut = 0; return NS_OK; }
  virtual nsresult SetSendBufferSize(uint32_t) { return NS_OK; }
  virtual nsresult GetKeepaliveEnabled(bool* aOut) { *aOut = false; return NS_OK; }
  virtual nsresult SetKeepaliveEnabled(bool) { return NS_OK; }
  virtual nsresult SetKeepaliveVals(int32_t, int32_t) { return NS_OK; }
  virtual nsresult SetFastOpenCallback(void*) { return NS_OK; }
  virtual nsresult GetFirstRetryError(nsresult* aOut) { *aOut = NS_OK; return NS_OK; }
  virtual nsresult GetResetIPFamilyPreference(bool* aOut) { *aOut = false; return NS_OK; }
  virtual nsresult GetEchConfigUsed(bool* aOut) { *aOut = false; return NS_OK; }
  virtual nsresult SetEchConfig(const nsACString&) { return NS_OK; }
  virtual nsresult ResolvedByTRR(bool* aOut) { *aOut = false; return NS_OK; }
  virtual nsresult GetEffectiveTRRMode(nsIRequest::TRRMode* aOut) { *aOut = nsIRequest::TRR_DEFAULT_MODE; return NS_OK; }
  virtual nsresult GetTrrSkipReason(nsITRRSkipReason::value* aOut) { *aOut = nsITRRSkipReason::TRR_UNSET; return NS_OK; }
  virtual nsresult GetRetryDnsIfPossible(bool* aOut) { *aOut = false; return NS_OK; }
  virtual nsresult GetStatus(nsresult* aOut) { *aOut = NS_OK; return NS_OK; }
  virtual nsresult SetLinger(bool, int16_t) { return NS_OK; }
  virtual nsresult GetQoSBits(uint8_t* aOut) { *aOut = 0; return NS_OK; }
  virtual nsresult SetQoSBits(uint8_t) { return NS_OK; }
};

#define NS_DECL_NSITRANSPORT                                                  \
  NS_IMETHOD OpenInputStream(uint32_t aFlags, uint32_t aSegmentSize,          \
                             uint32_t aSegmentCount,                          \
                             nsIInputStream** _retval) override;              \
  NS_IMETHOD OpenOutputStream(uint32_t aFlags, uint32_t aSegmentSize,         \
                              uint32_t aSegmentCount,                         \
                              nsIOutputStream** _retval) override;            \
  NS_IMETHOD Close(nsresult aReason) override;                                \
  NS_IMETHOD SetEventSink(nsITransportEventSink* aSink,                       \
                          nsIEventTarget* aEventTarget) override;

#define NS_DECL_NSISOCKETTRANSPORT                                            \
  NS_IMETHOD GetHost(nsACString& aHost) override;                             \
  NS_IMETHOD GetPort(int32_t* aPort) override;                                \
  NS_IMETHOD GetOriginAttributes(mozilla::OriginAttributes*) override;        \
  NS_IMETHOD SetOriginAttributes(const mozilla::OriginAttributes&) override;  \
  NS_IMETHOD GetScriptableOriginAttributes(JSContext*, JS::MutableHandle<JS::Value>) override; \
  NS_IMETHOD SetScriptableOriginAttributes(JSContext*, JS::Handle<JS::Value>) override;                                \
  NS_IMETHOD GetPeerAddr(mozilla::net::NetAddr* aAddr) override;              \
  NS_IMETHOD GetSelfAddr(mozilla::net::NetAddr* aAddr) override;              \
  NS_IMETHOD GetScriptablePeerAddr(nsINetAddr** aOut) override;               \
  NS_IMETHOD GetScriptableSelfAddr(nsINetAddr** aOut) override;               \
  NS_IMETHOD Bind(mozilla::net::NetAddr* aLocalAddr) override;                \
  NS_IMETHOD GetTlsSocketControl(class nsITLSSocketControl** aOut) override;  \
  NS_IMETHOD GetSecurityCallbacks(nsIInterfaceRequestor** aOut) override;     \
  NS_IMETHOD SetSecurityCallbacks(nsIInterfaceRequestor* aIn) override;       \
  NS_IMETHOD IsAlive(bool* aAlive) override;                                  \
  NS_IMETHOD GetTimeout(uint32_t aType, uint32_t* aValue) override;           \
  NS_IMETHOD SetTimeout(uint32_t aType, uint32_t aValue) override;            \
  NS_IMETHOD SetReuseAddrPort(bool aReuse) override;                          \
  NS_IMETHOD GetConnectionFlags(uint32_t* aFlags) override;                   \
  NS_IMETHOD SetConnectionFlags(uint32_t aFlags) override;                    \
  NS_IMETHOD SetIsTRRConnection(bool aVal) override;                          \
  NS_IMETHOD GetIsTRRConnection(bool* aVal) override;                         \
  NS_IMETHOD SetTlsFlags(uint32_t aFlags) override;                           \
  NS_IMETHOD GetTlsFlags(uint32_t* aFlags) override;                          \
  NS_IMETHOD GetRecvBufferSize(uint32_t* aSize) override;                     \
  NS_IMETHOD SetRecvBufferSize(uint32_t aSize) override;                      \
  NS_IMETHOD GetSendBufferSize(uint32_t* aSize) override;                     \
  NS_IMETHOD SetSendBufferSize(uint32_t aSize) override;                      \
  NS_IMETHOD GetKeepaliveEnabled(bool* aEnabled) override;                    \
  NS_IMETHOD SetKeepaliveEnabled(bool aEnabled) override;                     \
  NS_IMETHOD SetKeepaliveVals(int32_t aIdle, int32_t aRetry) override;        \
  NS_IMETHOD GetResetIPFamilyPreference(bool* aReset) override;               \
  NS_IMETHOD GetEchConfigUsed(bool* aUsed) override;                          \
  NS_IMETHOD SetEchConfig(const nsACString& aEch) override;                   \
  NS_IMETHOD ResolvedByTRR(bool* aResolved) override;                         \
  NS_IMETHOD GetEffectiveTRRMode(nsIRequest::TRRMode* aMode) override;        \
  NS_IMETHOD GetTrrSkipReason(nsITRRSkipReason::value* aReason) override;     \
  NS_IMETHOD GetRetryDnsIfPossible(bool* aRetry) override;                    \
  NS_IMETHOD GetStatus(nsresult* aStatus) override;                           \
  NS_IMETHOD SetLinger(bool aPolarity, int16_t aTimeout) override;            \
  NS_IMETHOD GetQoSBits(uint8_t* aQoSBits) override;                          \
  NS_IMETHOD SetQoSBits(uint8_t aQoSBits) override;
