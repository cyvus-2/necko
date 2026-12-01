#pragma once
#include <cstdint>
namespace mozilla::net::happy_eyeballs {
enum class ConnectionAttemptHttpVersions : uint8_t {
  H1 = 1,
  H2 = 2,
  H3 = 3,
};
}
