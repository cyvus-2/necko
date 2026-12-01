#pragma once
#include "nsISupports.h"
#include "nsString.h"
namespace mozilla::net {
class DictionaryCacheEntry : public nsISupports {
 public:
  NS_INLINE_DECL_THREADSAFE_REFCOUNTING(DictionaryCacheEntry)
  nsresult QueryInterface(REFNSIID, void**) override { return NS_NOINTERFACE; }
};
}  // namespace mozilla::net
