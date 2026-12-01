#pragma once
#include "nsISupports.h"
#include "nsString.h"
class nsIClassOfService : public nsISupports {
 public:
  enum : uint32_t {
    Leader = 1 << 0,
    Follower = 1 << 1,
    Speculative = 1 << 2,
    Background = 1 << 3,
    Unblocked = 1 << 4,
    Throttleable = 1 << 5,
    UrgentStart = 1 << 6,
    DontThrottle = 1 << 7,
    Tail = 1 << 8,
    TailAllowed = 1 << 9,
    TailForbidden = 1 << 10,
  };
};
struct ClassOfService {
  uint32_t mFlags = 0;
  bool mIncremental = false;
  uint32_t Flags() const { return mFlags; }
  bool Incremental() const { return mIncremental; }
};
