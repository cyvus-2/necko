#pragma once
#include <new>

namespace mozilla {
using fallible_t = std::nothrow_t;
inline constexpr const fallible_t& fallible = std::nothrow;
}  // namespace mozilla
