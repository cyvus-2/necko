#pragma once
#include <cstdio>
#define SprintfLiteral(buf, ...) std::snprintf(buf, sizeof(buf), __VA_ARGS__)
