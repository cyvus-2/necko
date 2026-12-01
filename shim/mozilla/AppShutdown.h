#pragma once
namespace mozilla {
enum class ShutdownPhase {
  NotInShutdown = 0,
  AppShutdownConfirmed = 1,
  AppShutdownNetTeardown = 2,
  XPCOMWillShutdown = 3,
  XPCOMShutdown = 4,
};
class AppShutdown {
 public:
  static bool IsInOrBeyond(ShutdownPhase) { return false; }
};
}  // namespace mozilla
