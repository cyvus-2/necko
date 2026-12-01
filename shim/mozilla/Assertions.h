#pragma once
#include <cassert>
#include <cstdlib>
#include <utility>

#define MOZ_ASSERT(cond, ...) assert(cond)
#define MOZ_ALWAYS_TRUE(expr) do { if (!(expr)) {} } while (0)
#define MOZ_ASSERT_IF(cond1, cond2, ...) assert(!(cond1) || (cond2))
#define MOZ_DIAGNOSTIC_ASSERT(cond, ...) assert(cond)
#define MOZ_COUNT_CTOR(T) ((void)0)
#define MOZ_COUNT_DTOR(T) ((void)0)
#define MOZ_RELEASE_ASSERT(cond, ...) \
  do {                                \
    if (!(cond)) std::abort();        \
  } while (0)
#define MOZ_ASSERT_UNREACHABLE(...) std::abort()
#define MOZ_CRASH(...) std::abort()
#define MOZ_MAKE_COMPILER_ASSUME_IS_UNREACHABLE(...) __builtin_unreachable()
#define MOZ_STATIC_ASSERT(cond, msg) static_assert(cond, msg)

namespace mozilla {
template <typename T>
struct DebugOnly {
  T value;
  DebugOnly() = default;
  DebugOnly(const T& v) : value(v) {}
  DebugOnly(T&& v) : value(std::move(v)) {}
  DebugOnly& operator=(const T& v) {
    value = v;
    return *this;
  }
  operator T&() { return value; }
  operator const T&() const { return value; }
};
}  // namespace mozilla
