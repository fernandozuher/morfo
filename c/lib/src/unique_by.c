#include "morfo/unique_by.h"

#include <assert.h>

/* The survivor's key is carried rather than recomputed, so `key` is
 * called n times and not 2n - 2. */
#define MORFO_UNIQUE_BY_DEFINE(suffix, T) \
    size_t morfo_unique_by_##suffix(T *v, size_t n, T (*key)(T)) { \
        assert(n == 0 || v != nullptr); \
        assert(key != nullptr); \
        if (n == 0) { \
            return 0; \
        } \
        size_t writer = 0; \
        T written_key = key(v[0]); \
        for (size_t seeker = 1; seeker < n; seeker++) { \
            const T seen_key = key(v[seeker]); \
            if (seen_key != written_key) { \
                writer++; \
                v[writer] = v[seeker]; \
                written_key = seen_key; \
            } \
        } \
        return writer + 1; \
    }

MORFO_UNIQUE_BY_DEFINE(int, int)
MORFO_UNIQUE_BY_DEFINE(long, long)
MORFO_UNIQUE_BY_DEFINE(longlong, long long)
MORFO_UNIQUE_BY_DEFINE(double, double)
MORFO_UNIQUE_BY_DEFINE(float, float)
MORFO_UNIQUE_BY_DEFINE(char, char)
