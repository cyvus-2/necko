#pragma once
#include "nsCOMPtr.h"
#include "nsThreadUtils.h"
template <class T>
inline void NS_ProxyRelease(const char*, nsIEventTarget*, already_AddRefed<T> aObj) {
  RefPtr<T> drop(std::move(aObj));
}
