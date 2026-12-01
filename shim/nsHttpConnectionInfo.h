#pragma once
#include <cstdint>
#include "mozilla/OriginAttributes.h"
#include "nsISupportsImpl.h"
#include "nsString.h"

namespace mozilla::net {
class nsProxyInfo : public nsISupports {
 public:
  NS_INLINE_DECL_THREADSAFE_REFCOUNTING(nsProxyInfo)
  nsresult QueryInterface(REFNSIID, void**) override { return NS_NOINTERFACE; }
  const nsCString& Host() const { return mHost; }
  int32_t Port() const { return mPort; }
  const nsCString& Type() const { return mType; }
  nsresult GetHost(nsACString& out) const { out = mHost; return NS_OK; }
  nsresult GetType(nsACString& out) const { out = mType; return NS_OK; }
  nsCString mHost;
  nsCString mType;
  int32_t mPort = -1;
};

class nsHttpConnectionInfo {
 public:
  NS_INLINE_DECL_THREADSAFE_REFCOUNTING(nsHttpConnectionInfo)
  nsHttpConnectionInfo(const nsACString& aOriginHost = EmptyCString(),
                       int32_t aOriginPort = 443,
                       bool aEndToEndSSL = true)
      : mOrigin(aOriginHost),
        mRoutedHost(aOriginHost),
        mOriginPort(aOriginPort),
        mRoutedPort(aOriginPort),
        mEndToEndSSL(aEndToEndSSL) {
    mHashKey = mOrigin;
    mHashKey.Append(':');
    mHashKey.AppendInt(mOriginPort);
  }
  const nsCString& HashKey() const { return mHashKey; }
  const nsCString& GetOrigin() const { return mOrigin; }
  const char* Origin() const { return mOrigin.get(); }
  int32_t OriginPort() const { return mOriginPort; }
  const nsCString& GetRoutedHost() const { return mRoutedHost; }
  const char* RoutedHost() const { return mRoutedHost.get(); }
  int32_t RoutedPort() const { return mRoutedPort; }
  const OriginAttributes& GetOriginAttributes() const { return mOA; }
  bool EndToEndSSL() const { return mEndToEndSSL; }
  bool FirstHopSSL() const { return mEndToEndSSL; }
  bool UsingHttpsProxy() const { return mUsingHttpProxy; }
  bool UsingHttpProxy() const { return mUsingHttpProxy; }
  bool UsingProxy() const { return mUsingHttpProxy; }
  bool UsingConnect() const { return mUsingConnect; }
  void SetUsingHttpProxy(bool v) { mUsingHttpProxy = v; }
  void SetUsingConnect(bool v) { mUsingConnect = v; }
  bool IsHttp3() const { return false; }
  bool IsHttp3ProxyConnection() const { return false; }
  bool IsWildCard() const { return false; }
  bool GetAnonymous() const { return false; }
  bool GetPrivate() const { return false; }
  bool GetNoSpdy() const { return false; }
  bool GetBeConservative() const { return false; }
  bool GetFallbackConnection() const { return false; }
  bool GetWebTransport() const { return false; }
  bool GetIsTrrServiceChannel() const { return false; }
  const nsCString& GetNPNToken() const { return mNpn; }
  const nsCString& GetUsername() const { return mUser; }
  nsProxyInfo* ProxyInfo() const { return nullptr; }
  const char* ProxyHost() const { return nullptr; }
  int32_t ProxyPort() const { return -1; }
  uint32_t GetTlsFlags() const { return 0; }
  bool RoutedPortValid() const { return mRoutedPort > 0; }
  nsCString mHashKey;
  nsCString mOrigin;
  nsCString mRoutedHost;
  nsCString mNpn;
  nsCString mUser;
  OriginAttributes mOA;
  int32_t mOriginPort = 443;
  int32_t mRoutedPort = 443;
  bool mEndToEndSSL = true;
  bool mUsingHttpProxy = false;
  bool mUsingConnect = false;
 private:
  ~nsHttpConnectionInfo() = default;
};
}  // namespace mozilla::net
