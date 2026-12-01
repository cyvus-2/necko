#pragma once
#include <cstdlib>
#include "mozilla/mozalloc.h"
[[noreturn]] inline void mozalloc_handle_oom(size_t) { std::abort(); }
