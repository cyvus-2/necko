#pragma once
#include <cstdlib>
#include <new>
#define moz_xmalloc std::malloc
#define moz_xcalloc std::calloc
#define moz_xrealloc std::realloc
#define moz_xstrdup strdup
