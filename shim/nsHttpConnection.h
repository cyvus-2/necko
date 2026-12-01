#pragma once
#include "nsAHttpConnection.h"
#include "nsHttpConnectionInfo.h"
#include "nsIInputStream.h"
#include "nsISocketTransport.h"
#include "nsITLSSocketControl.h"

namespace mozilla::net {
class HttpConnectionBase : public nsAHttpConnection {
 public:
  NS_DECL_ISUPPORTS_INHERITED
  virtual nsresult Init(nsHttpConnectionInfo* ci, uint16_t,
                        nsISocketTransport* trans, nsIAsyncInputStream* in,
                        nsIAsyncOutputStream* out, bool, nsresult,
                        nsIInterfaceRequestor*, PRIntervalTime, bool = false) {
    mConnInfo = ci;
    mTransport = trans;
    mInput = in;
    mOutput = out;
    return NS_OK;
  }
  virtual bool CanDirectlyActivate() { return true; }
  virtual bool IsExperienced() { return true; }
  virtual bool UsingSpdy() { return true; }
  virtual bool UsingHttp3() { return false; }
  virtual bool IsProxyConnectInProgress() override { return false; }
  virtual bool LastTransactionExpectedNoContent() override { return false; }
  virtual void SetLastTransactionExpectedNoContent(bool) override {}
  virtual int64_t BytesWritten() override { return 0; }
  virtual void SetSecurityCallbacks(nsIInterfaceRequestor*) override {}
  virtual void SetTrafficCategory(HttpTrafficCategory) override {}
  virtual nsresult GetSelfAddr(NetAddr*) override { return NS_ERROR_NOT_AVAILABLE; }
  virtual nsresult GetPeerAddr(NetAddr*) override { return NS_ERROR_NOT_AVAILABLE; }
  virtual bool ResolvedByTRR() override { return false; }
  virtual nsIRequest::TRRMode EffectiveTRRMode() override { return nsIRequest::TRR_DEFAULT_MODE; }
  virtual nsITRRSkipReason::value TRRSkipReason() override { return nsITRRSkipReason::TRR_UNSET; }
  virtual bool GetEchConfigUsed() override { return false; }
  virtual PRIntervalTime LastWriteTime() override { return 0; }
  virtual void SetCloseReason(ConnectionCloseReason) override {}
  virtual nsresult OnHeadersAvailable(nsAHttpTransaction*, nsHttpRequestHead*,
                                      nsHttpResponseHead*, bool*) override {
    return NS_OK;
  }
  virtual nsresult ResumeSend() override { return NS_OK; }
  virtual nsresult ResumeRecv() override { return NS_OK; }
  virtual nsresult ForceSend() override { return NS_OK; }
  virtual nsresult ForceRecv() override { return NS_OK; }
  virtual void CloseTransaction(nsAHttpTransaction*, nsresult) override {}
  virtual void GetConnectionInfo(nsHttpConnectionInfo** out) override {
    if (out) {
      *out = mConnInfo.get();
      if (*out) (*out)->AddRef();
    }
  }
  virtual nsresult TakeTransport(nsISocketTransport**, nsIAsyncInputStream**,
                                 nsIAsyncOutputStream**) override {
    return NS_ERROR_NOT_IMPLEMENTED;
  }
  virtual WebTransportSessionBase* GetWebTransportSession(nsAHttpTransaction*) override {
    return nullptr;
  }
  virtual void GetTLSSocketControl(nsITLSSocketControl** out) override {
    if (out) {
      *out = mTlsControl.get();
      if (*out) (*out)->AddRef();
    }
  }
  virtual bool IsPersistent() override { return true; }
  virtual bool IsReused() override { return mReused; }
  virtual void DontReuse() override { mDontReuse = true; }
  virtual nsresult PushBack(const char*, uint32_t) override { return NS_OK; }
  virtual already_AddRefed<HttpConnectionBase> TakeHttpConnection() override {
    return do_AddRef(this);
  }
  virtual already_AddRefed<HttpConnectionBase> HttpConnection() override {
    return do_AddRef(this);
  }
  virtual nsISocketTransport* Transport() override { return mTransport.get(); }
  virtual HttpVersion Version() override { return HttpVersion::v2_0; }
  virtual void CurrentBrowserIdChanged(uint64_t) override {}
  virtual void SetTransactionCaps(uint32_t) {}
  virtual void BootstrapTimings(void*) {}
  virtual void SetEvent(nsresult) {}
  virtual PRIntervalTime Rtt() { return 0; }

  RefPtr<nsHttpConnectionInfo> mConnInfo;
  RefPtr<nsISocketTransport> mTransport;
  RefPtr<nsIAsyncInputStream> mInput;
  RefPtr<nsIAsyncOutputStream> mOutput;
  RefPtr<nsITLSSocketControl> mTlsControl;
  bool mReused = false;
  bool mDontReuse = false;
};

class nsHttpConnection : public HttpConnectionBase {
 public:
  nsHttpConnection() = default;
};
}  // namespace mozilla::net
