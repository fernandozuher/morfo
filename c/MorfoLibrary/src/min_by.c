#include "morfo/min_by.h"

#include <assert.h>

/* Strictly smaller, for the reason morfo_max_by is strictly greater: the
 * first of a tied run stays. */
#define MORFO_MIN_BY_DEFINE(suffix, T) \
    T morfo_min_by_##suffix(const T *v, size_t n, int (*cmp)(T, T)) { \
        assert(n > 0 && v != nullptr); \
        assert(cmp != nullptr); \
        T smallest = v[0]; \
        for (size_t i = 1; i < n; i++) { \
            if (cmp(v[i], smallest) < 0) { \
                smallest = v[i]; \
            } \
        } \
        return smallest; \
    }

MORFO_MIN_BY_DEFINE(int, int)
MORFO_MIN_BY_DEFINE(long, long)
MORFO_MIN_BY_DEFINE(longlong, long long)
MORFO_MIN_BY_DEFINE(double, double)
MORFO_MIN_BY_DEFINE(float, float)
MORFO_MIN_BY_DEFINE(char, char)
