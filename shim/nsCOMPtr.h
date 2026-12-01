#pragma once
#include "mozilla/RefPtr.h"
#include "nsISupports.h"

template <class T>
using nsCOMPtr = RefPtr<T>;

struct do_QueryInterface_helper {
  nsISupports* mRaw;
  nsresult* mErr;
  template <class T>
  operator nsCOMPtr<T>() const {
    if (!mRaw) {
      if (mErr) *mErr = NS_ERROR_NULL_POINTER;
      return nullptr;
    }
    void* out = nullptr;
    nsresult rv = mRaw->QueryInterface(NS_GET_IID(T), &out);
    if (mErr) *mErr = rv;
    if (NS_FAILED(rv) || !out) return nullptr;
    return already_AddRefed<T>(static_cast<T*>(out));
  }
};

inline do_QueryInterface_helper do_QueryInterface(nsISupports* aRaw, nsresult* aErr = nullptr) {
  return {aRaw, aErr};
}
template <class T>
inline do_QueryInterface_helper do_QueryInterface(const RefPtr<T>& aRaw, nsresult* aErr = nullptr) {
  return {aRaw.get(), aErr};
}

template <class T>
inline RefPtr<T> do_QueryObject(nsISupports* aRaw) {
  if (!aRaw) return nullptr;
  void* out = nullptr;
  if (NS_SUCCEEDED(aRaw->QueryInterface(NS_GET_IID(T), &out)) && out) {
    return already_AddRefed<T>(static_cast<T*>(out));
  }
  return nullptr;
}
template <class T, class U>
inline RefPtr<T> do_QueryObject(const RefPtr<U>& aRaw) {
  return do_QueryObject<T>(aRaw.get());
}
