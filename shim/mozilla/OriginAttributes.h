#pragma once
#include "nsString.h"

namespace mozilla {
class OriginAttributes {
 public:
  uint32_t mPrivateBrowsingId = 0;
  uint32_t mUserContextId = 0;
  nsString mFirstPartyDomain;
  nsString mPartitionKey;
  bool IsPrivateBrowsing() const { return mPrivateBrowsingId != 0; }
  void CreateSuffix(nsACString& aOut) const { aOut.Truncate(); }
  bool operator==(const OriginAttributes& o) const {
    return mPrivateBrowsingId == o.mPrivateBrowsingId &&
           mUserContextId == o.mUserContextId &&
           mFirstPartyDomain == o.mFirstPartyDomain &&
           mPartitionKey == o.mPartitionKey;
  }
  bool operator!=(const OriginAttributes& o) const { return !(*this == o); }
};
}  // namespace mozilla
