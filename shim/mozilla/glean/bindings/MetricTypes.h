#pragma once
#include <cstdint>
#include "nsString.h"
#include "mozilla/TimeStamp.h"

namespace mozilla::glean {
struct DummyMetric {
  void Add(int64_t = 1) const {}
  void Set(int64_t = 0) const {}
  void Set(bool) const {}
  void Set(const nsACString&) const {}
  void Accumulate(int64_t = 0) const {}
  void AccumulateSingleSample(int64_t = 0) const {}
  void AccumulateTimeDelta(TimeStamp) const {}
  void AccumulateRawDuration(TimeDuration) const {}
  const DummyMetric& Get(const nsACString&) const { return *this; }
  const DummyMetric& Get(const char*) const { return *this; }
  template <typename... Args>
  void Record(Args&&...) const {}
};
namespace impl {
struct DenominatorMetric : DummyMetric {
  void AddToDenominator(int64_t = 1) const {}
};
struct NumeratorMetric : DummyMetric {
  void AddToNumerator(int64_t = 1) const {}
};
}  // namespace impl
}  // namespace mozilla::glean
