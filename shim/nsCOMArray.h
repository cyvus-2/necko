#pragma once
#include "nsTArray.h"
#include "nsCOMPtr.h"
template <class T>
class nsCOMArray {
 public:
  int32_t Count() const { return static_cast<int32_t>(mArr.size()); }
  bool AppendObject(T* aObj) { mArr.AppendElement(aObj); return true; }
  T* ObjectAt(int32_t i) const { return mArr[i].get(); }
  void Clear() { mArr.Clear(); }
 private:
  nsTArray<nsCOMPtr<T>> mArr;
};
