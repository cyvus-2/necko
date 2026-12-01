#pragma once
#include "nsISupports.h"
#include "nsString.h"

class nsIHttpHeaderVisitor : public nsISupports {
 public:
  virtual nsresult VisitHeader(const nsACString& aHeader,
                               const nsACString& aValue) = 0;
};
