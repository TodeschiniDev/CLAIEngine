// Force-included before every Recast/Detour file (like lua_config.h for Lua).
// qsort is unstable and differs per system: tied items would come out in different orders on Windows and
// Linux (different navmesh). Here it becomes a stable sort, the same everywhere.
#pragma once
#include <stdlib.h>
#include <string.h>

static inline void clai_stable_sort(void* base, size_t n, size_t len, int (*compare)(const void*, const void*)) {
    unsigned char* b = (unsigned char*)base;
    unsigned char temp[64];
    if (len > sizeof temp) abort();
    for (size_t i = 1; i < n; i++) {  // insercao: estavel; as listas do Recast sao curtas
        memcpy(temp, b + i * len, len);
        size_t j = i;
        while (j > 0 && compare(b + (j - 1) * len, temp) > 0) {
            memcpy(b + j * len, b + (j - 1) * len, len);
            j--;
        }
        memcpy(b + j * len, temp, len);
    }
}
#define qsort clai_stable_sort
