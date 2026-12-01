#pragma once
#include <cstdio>

namespace mozilla {
enum class LogLevel { Disabled = 0, Error = 1, Warning = 2, Info = 3, Debug = 4, Verbose = 5 };
class LogModule {
 public:
  explicit LogModule(const char* = nullptr) {}
};
class LazyLogModule {
 public:
  explicit constexpr LazyLogModule(const char* = nullptr) {}
  operator LogModule*() const { return nullptr; }
};
inline bool MOZ_LOG_TEST(LogModule*, LogLevel) { return false; }
}  // namespace mozilla

#define MOZ_LOG(module, level, args) ((void)0)
#define MOZ_LOG_ENABLED(module, level) (false)
