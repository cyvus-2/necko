#pragma once
#include <chrono>
#include <cstdint>

namespace mozilla {
class TimeDuration {
 public:
  constexpr TimeDuration() = default;
  static constexpr TimeDuration FromSeconds(double s) {
    return TimeDuration(int64_t(s * 1e9));
  }
  static constexpr TimeDuration FromMilliseconds(double ms) {
    return TimeDuration(int64_t(ms * 1e6));
  }
  static constexpr TimeDuration FromMicroseconds(double us) {
    return TimeDuration(int64_t(us * 1e3));
  }
  static constexpr TimeDuration Zero() { return TimeDuration(0); }
  static constexpr TimeDuration Forever() { return TimeDuration(INT64_MAX); }
  double ToSeconds() const { return double(mNanos) / 1e9; }
  double ToMilliseconds() const { return double(mNanos) / 1e6; }
  double ToMicroseconds() const { return double(mNanos) / 1e3; }
  bool operator==(const TimeDuration& o) const { return mNanos == o.mNanos; }
  bool operator!=(const TimeDuration& o) const { return mNanos != o.mNanos; }
  bool operator<(const TimeDuration& o) const { return mNanos < o.mNanos; }
  bool operator<=(const TimeDuration& o) const { return mNanos <= o.mNanos; }
  bool operator>(const TimeDuration& o) const { return mNanos > o.mNanos; }
  bool operator>=(const TimeDuration& o) const { return mNanos >= o.mNanos; }
  TimeDuration operator+(const TimeDuration& o) const { return TimeDuration(mNanos + o.mNanos); }
  TimeDuration operator-(const TimeDuration& o) const { return TimeDuration(mNanos - o.mNanos); }
  TimeDuration& operator+=(const TimeDuration& o) { mNanos += o.mNanos; return *this; }
  TimeDuration& operator-=(const TimeDuration& o) { mNanos -= o.mNanos; return *this; }
  explicit operator bool() const { return mNanos != 0; }
 private:
  explicit constexpr TimeDuration(int64_t ns) : mNanos(ns) {}
  int64_t mNanos = 0;
  friend class TimeStamp;
};

class TimeStamp {
 public:
  TimeStamp() = default;
  static TimeStamp Now() {
    auto ns = std::chrono::duration_cast<std::chrono::nanoseconds>(
                  std::chrono::steady_clock::now().time_since_epoch())
                  .count();
    return TimeStamp(ns ? ns : 1);
  }
  static TimeStamp NowLoRes() { return Now(); }
  bool IsNull() const { return mNanos == 0; }
  explicit operator bool() const { return !IsNull(); }
  TimeDuration operator-(const TimeStamp& o) const {
    return TimeDuration(mNanos - o.mNanos);
  }
  TimeStamp operator+(const TimeDuration& d) const {
    return TimeStamp(mNanos + d.mNanos);
  }
  TimeStamp operator-(const TimeDuration& d) const {
    return TimeStamp(mNanos - d.mNanos);
  }
  bool operator==(const TimeStamp& o) const { return mNanos == o.mNanos; }
  bool operator!=(const TimeStamp& o) const { return mNanos != o.mNanos; }
  bool operator<(const TimeStamp& o) const { return mNanos < o.mNanos; }
  bool operator<=(const TimeStamp& o) const { return mNanos <= o.mNanos; }
  bool operator>(const TimeStamp& o) const { return mNanos > o.mNanos; }
  bool operator>=(const TimeStamp& o) const { return mNanos >= o.mNanos; }
 private:
  explicit TimeStamp(int64_t ns) : mNanos(ns) {}
  int64_t mNanos = 0;
};
}  // namespace mozilla
