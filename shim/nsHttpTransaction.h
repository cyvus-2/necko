#pragma once
#include "nsAHttpTransaction.h"
#include "nsHttpConnectionInfo.h"
#include "nsHttpRequestHead.h"
#include "nsIClassOfService.h"
#include "mozilla/TimeStamp.h"

namespace mozilla::net {
class nsHttpTransaction : public nsAHttpTransaction {
 public:
  NS_DECL_THREADSAFE_ISUPPORTS
  nsHttpTransaction* QueryHttpTransaction() override { return this; }
  virtual int32_t Priority() const { return mPriority; }
  virtual ClassOfService GetClassOfService() const { return mClassOfService; }
  virtual uint64_t TopLevelOuterContentWindowId() const { return 0; }
  virtual bool RequestBodyIsStreaming() const { return mStreamingBody; }
  virtual uint32_t InitialRwin() const { return mInitialRwin; }
  virtual void SetHttpTrailers(nsCString&) {}
  virtual void SetHttp2Priority(uint32_t, uint8_t) {}
  virtual void SetResponseIsComplete() { mResponseComplete = true; }
  virtual void SetConnectRoute(const nsACString&) {}
  virtual void OnH2PushStream(nsAHttpTransaction*) {}
  virtual bool HasStickyConnection() const { return false; }
  virtual bool IsWebsocketUpgrade() const { return false; }
  virtual bool IsForWebTransport() override { return false; }
  virtual void SetHasExtendedCONNECT(bool) {}
  virtual bool GetHasExtendedCONNECT() const { return false; }
  virtual void Refused0RTT() {}
  virtual mozilla::TimeStamp GetFirstInterimResponseStart() const { return mFirstInterim; }
  virtual void SetFirstInterimResponseStart(mozilla::TimeStamp t, bool = false) { mFirstInterim = t; }
  virtual void SetResponseStart(mozilla::TimeStamp, bool = false) {}
  virtual void SetFinalResponseHeadersStart(mozilla::TimeStamp, bool = false) {}
  virtual uint64_t BrowserId() override { return mBrowserId; }
  virtual void DisableSpdy() override { mCaps |= NS_HTTP_DISALLOW_SPDY; }
  virtual void MakeNonSticky() override { mCaps &= ~NS_HTTP_STICKY_CONNECTION; }
  virtual void ReuseConnectionOnRestartOK(bool) override {}
  virtual void SetProxyConnectFailed() override {}
  virtual uint32_t Http1xTransactionCount() override { return 1; }
  virtual nsresult TakeSubTransactions(nsTArray<RefPtr<nsAHttpTransaction>>&) override {
    return NS_ERROR_NOT_IMPLEMENTED;
  }
  virtual void GetSecurityCallbacks(nsIInterfaceRequestor** out) override {
    if (out) *out = nullptr;
  }
  virtual void OnTransportStatus(nsITransport*, nsresult, int64_t) override {}

  int32_t mPriority = 0;
  uint32_t mCaps = NS_HTTP_ALLOW_KEEPALIVE;
  uint32_t mInitialRwin = 0;
  uint64_t mBrowserId = 0;
  ClassOfService mClassOfService;
  bool mStreamingBody = false;
  bool mResponseComplete = false;
  mozilla::TimeStamp mFirstInterim;
};
}  // namespace mozilla::net
