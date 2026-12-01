#pragma once
#include "nsISupports.h"
class nsIRequestContext : public nsISupports {
 public:
  virtual uint64_t GetID() { return 0; }
};
