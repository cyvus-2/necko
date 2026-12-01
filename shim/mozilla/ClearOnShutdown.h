#pragma once
#include <utility>
#include "mozilla/AppShutdown.h"
#include "nsThreadUtils.h"

namespace mozilla {
template <typename T>
inline void ClearOnShutdown(T*, ShutdownPhase = ShutdownPhase::XPCOMShutdown) {}

template <typename F>
inline void RunOnShutdown(F&&, ShutdownPhase = ShutdownPhase::XPCOMShutdown) {}
}  // namespace mozilla
