#pragma once
#include "nsThreadUtils.h"
#define NS_DISPATCH_NORMAL 0
namespace mozilla::components::SocketTransport {
inline nsCOMPtr<nsIEventTarget> Service() { return NS_GetMainThread(); }
}  // namespace mozilla::components::SocketTransport
