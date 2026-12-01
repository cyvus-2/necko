#pragma once
#include "mozilla/WeakPtr.h"
#include "nsCOMPtr.h"
#include "nsISupports.h"

#define NS_IWEAKREFERENCE_IID \
  {0x9188bc85, 0xf92e, 0x11d2, {0x81, 0xef, 0x00, 0x60, 0x08, 0x3a, 0x0b, 0xcf}}

class nsIWeakReference : public nsISupports {
 public:
  NS_INLINE_DECL_STATIC_IID(NS_IWEAKREFERENCE_IID)
  virtual nsresult QueryReferent(REFNSIID aIID, void** aInstancePtr) = 0;
};

class nsSupportsWeakReference;

class nsWeakReferenceImpl final : public nsIWeakReference {
 public:
  NS_DECL_ISUPPORTS
  explicit nsWeakReferenceImpl(nsSupportsWeakReference* aRef) : mRef(aRef) {}
  void Clear() { mRef = nullptr; }
  nsresult QueryReferent(REFNSIID aIID, void** aInstancePtr) override;
 private:
  ~nsWeakReferenceImpl() override = default;
  nsSupportsWeakReference* mRef;
};

class nsSupportsWeakReference : public nsISupports {
 public:
  ~nsSupportsWeakReference() override {
    if (mProxy) mProxy->Clear();
  }
  already_AddRefed<nsIWeakReference> GetWeakReference() {
    if (!mProxy) mProxy = new nsWeakReferenceImpl(this);
    return do_AddRef(static_cast<nsIWeakReference*>(mProxy.get()));
  }
 private:
  RefPtr<nsWeakReferenceImpl> mProxy;
};

inline nsresult nsWeakReferenceImpl::QueryReferent(REFNSIID aIID, void** aInstancePtr) {
  if (!mRef) return NS_ERROR_NULL_POINTER;
  return mRef->QueryInterface(aIID, aInstancePtr);
}
inline uint32_t nsWeakReferenceImpl::AddRef() { return ++mRefCnt; }
inline uint32_t nsWeakReferenceImpl::Release() {
  uint32_t c = --mRefCnt;
  if (c == 0) delete this;
  return c;
}
inline nsresult nsWeakReferenceImpl::QueryInterface(REFNSIID aIID, void** aOut) {
  if (!aOut) return NS_ERROR_INVALID_POINTER;
  if (aIID.Equals(NS_GET_IID(nsIWeakReference)) || aIID.Equals(NS_GET_IID(nsISupports))) {
    AddRef();
    *aOut = this;
    return NS_OK;
  }
  return NS_NOINTERFACE;
}

using nsISupportsWeakReference = nsSupportsWeakReference;
using nsWeakPtr = nsCOMPtr<nsIWeakReference>;

inline nsWeakPtr do_GetWeakReference(nsSupportsWeakReference* aObj, nsresult* aRv = nullptr) {
  if (!aObj) {
    if (aRv) *aRv = NS_ERROR_NULL_POINTER;
    return nullptr;
  }
  if (aRv) *aRv = NS_OK;
  return aObj->GetWeakReference();
}

struct do_QueryReferent_helper {
  nsIWeakReference* mWeak;
  nsresult* mRv;
  template <class T>
  operator RefPtr<T>() const {
    if (!mWeak) {
      if (mRv) *mRv = NS_ERROR_NULL_POINTER;
      return nullptr;
    }
    void* out = nullptr;
    nsresult rv = mWeak->QueryReferent(NS_GET_IID(T), &out);
    if (mRv) *mRv = rv;
    if (NS_FAILED(rv) || !out) return nullptr;
    return already_AddRefed<T>(static_cast<T*>(out));
  }
};

inline do_QueryReferent_helper do_QueryReferent(nsIWeakReference* aWeak, nsresult* aRv = nullptr) {
  return {aWeak, aRv};
}
inline do_QueryReferent_helper do_QueryReferent(const nsWeakPtr& aWeak, nsresult* aRv = nullptr) {
  return {aWeak.get(), aRv};
}
