#pragma once
#include <functional>

namespace mozilla {
template <typename Sig>
using FunctionRef = std::function<Sig>;
}  // namespace mozilla
