#pragma once
#include "mozilla/glean/NetwerkProtocolHttpMetrics.h"
namespace mozilla::glean {
namespace security_ct {
inline DummyMetric sct_verification;
}
namespace sct_signature_cache {
inline impl::DenominatorMetric total;
inline impl::NumeratorMetric hits;
}
}  // namespace mozilla::glean
