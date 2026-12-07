#include "morfo/unique.h"

#include <assert.h>

#define MORFO_UNIQUE_DEFINE(suffix, T) \
    size_t morfo_unique_##suffix(T *v, size_t n) { \
        assert(n == 0 || v != nullptr); \
        if (n == 0) { \
            return 0; \
        } \
        size_t writer = 0; \
        for (size_t seeker = 1; seeker < n; seeker++) { \
            if (v[seeker] != v[writer]) { \
                writer++; \
                v[writer] = v[seeker]; \
            } \
        } \
        return writer + 1; \
    }

MORFO_UNIQUE_DEFINE(int, int)
MORFO_UNIQUE_DEFINE(long, long)
MORFO_UNIQUE_DEFINE(longlong, long long)
MORFO_UNIQUE_DEFINE(double, double)
MORFO_UNIQUE_DEFINE(float, float)
