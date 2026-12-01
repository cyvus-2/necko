#pragma once
#include "nsISupports.h"
#include "nsString.h"
namespace mozilla::net {
class WebTransportSessionBase : public nsISupports {
 public:
  NS_INLINE_DECL_THREADSAFE_REFCOUNTING(WebTransportSessionBase)
  nsresult QueryInterface(REFNSIID, void**) override { return NS_NOINTERFACE; }
 protected:
  virtual ~WebTransportSessionBase() = default;
};
class Http2WebTransportSession;
}  // namespace mozilla::net
