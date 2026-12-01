#pragma once
#include <cstddef>
namespace mozilla {
using MallocSizeOf = size_t (*)(const void*);
}
#define MOZ_DEFINE_MALLOC_SIZE_OF(fn) \
  static size_t fn(const void*) { return 0; }
#define MOZ_COLLECT_REPORT(...) ((void)0)
