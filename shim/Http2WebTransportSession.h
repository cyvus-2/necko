#pragma once
#include <cstdint>
#include "Http2StreamTunnel.h"
#include "WebTransportSessionBase.h"

namespace mozilla::net {
struct Http2WebTransportInitialSettings {
  uint32_t mInitialMaxData = 0;
  uint32_t mInitialMaxStreamDataUni = 0;
  uint32_t mInitialMaxStreamDataBidi = 0;
  uint32_t mInitialMaxStreamsUni = 0;
  uint32_t mInitialMaxStreamsBidi = 0;
  uint32_t mInitialLocalMaxStreamsUnidi = 16;
  uint32_t mInitialLocalMaxStreamsBidi = 16;
  uint32_t mInitialLocalMaxStreamDataUnidi = 0x100000;
  uint32_t mInitialLocalMaxStreamDataBidi = 0x100000;
  uint64_t mInitialLocalMaxData = 0x3FFFFFFFFFFFFFFF;
};

class Http2WebTransportSession : public Http2StreamTunnel {
 public:
  Http2WebTransportSession(Http2Session* aSession, int32_t aPriority,
                           uint64_t aBcId, nsHttpConnectionInfo* aCi,
                           const Http2WebTransportInitialSettings&)
      : Http2StreamTunnel(aSession, aPriority, aBcId, aCi) {}
  WebTransportSessionBase* GetHttp2WebTransportSessionImpl() { return nullptr; }
};
}  // namespace mozilla::net
