#pragma once
#include "nsIStandardURL.h"
#include "nsURLHelper.h"
namespace mozilla::net {
class nsStandardURL : public nsIStandardURL {
 public:
  class Mutator : public nsIStandardURLMutator {
   public:
    NS_INLINE_DECL_THREADSAFE_REFCOUNTING(Mutator)
    nsresult QueryInterface(REFNSIID, void**) override { return NS_NOINTERFACE; }
   private:
    ~Mutator() = default;
  };
};
}  // namespace mozilla::net
class NS_MutateURI {
 public:
  explicit NS_MutateURI(nsISupports*) {}
  template <typename Method, typename... Args>
  NS_MutateURI& Apply(Method, Args&&...) { return *this; }
  nsresult Finalize(nsCOMPtr<nsIURI>& aOut) {
    aOut = nullptr;
    return NS_ERROR_NOT_IMPLEMENTED;
  }
};
