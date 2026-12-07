#include "morfo/chunk_by.h"

#include <assert.h>

/* The first run opens before the loop, so the loop only ever opens the
 * next one — and there is no final run to close, a run being only where
 * it starts. Starting at 1 and looking back keeps `n - 1` from being
 * computed on an empty array. */
#define MORFO_CHUNK_BY_DEFINE(suffix, T) \
    size_t morfo_chunk_by_##suffix(const T *v, size_t n, bool (*same)(T, T), size_t *starts) { \
        if (n == 0) { \
            return 0; \
        } \
        assert(v != nullptr); \
        assert(same != nullptr); \
        assert(starts != nullptr); \
        starts[0] = 0; \
        size_t runs = 1; \
        for (size_t i = 1; i < n; i++) { \
            if (!same(v[i - 1], v[i])) { \
                starts[runs] = i; \
                runs++; \
            } \
        } \
        return runs; \
    }

MORFO_CHUNK_BY_DEFINE(int, int)
MORFO_CHUNK_BY_DEFINE(long, long)
MORFO_CHUNK_BY_DEFINE(longlong, long long)
MORFO_CHUNK_BY_DEFINE(double, double)
MORFO_CHUNK_BY_DEFINE(float, float)
MORFO_CHUNK_BY_DEFINE(char, char)
