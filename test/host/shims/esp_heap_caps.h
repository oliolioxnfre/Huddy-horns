// Host-test shim — map PSRAM allocation onto the standard heap.
#pragma once
#include <cstdlib>
#define MALLOC_CAP_SPIRAM 0
#define MALLOC_CAP_8BIT   0
inline void* heap_caps_realloc(void* p, size_t s, int) { return realloc(p, s); }
