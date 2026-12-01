#pragma once
#include "nsISupports.h"
#include "nsString.h"

class nsIHandleReportCallback : public nsISupports {};
class nsIMemoryReporter : public nsISupports {
 public:
  enum { KIND_HEAP = 1, UNITS_BYTES = 0 };
  virtual nsresult CollectReports(nsIHandleReportCallback*, nsISupports*, bool) = 0;
};
inline nsresult RegisterStrongMemoryReporter(already_AddRefed<nsIMemoryReporter>) {
  return NS_OK;
}
inline nsresult RegisterStrongMemoryReporter(nsIMemoryReporter*) { return NS_OK; }
inline nsresult UnregisterStrongMemoryReporter(nsIMemoryReporter*) { return NS_OK; }
