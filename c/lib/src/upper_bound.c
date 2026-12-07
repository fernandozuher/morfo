#include "morfo/upper_bound.h"

#include <assert.h>

/* The one difference from morfo_lower_bound is the comparison: <= here
 * against < there, which is what moves the answer past a run of equals
 * instead of stopping in front of it. The midpoint is the same
 * lo + (hi - lo) / 2, for the same reason. */
#define MORFO_UPPER_BOUND_DEFINE(suffix, T) \
    size_t morfo_upper_bound_##suffix(const T *v, size_t n, T x) { \
        assert(n == 0 || v != nullptr); \
        size_t lo = 0; \
        size_t hi = n; \
        while (lo < hi) { \
            size_t mid = lo + (hi - lo) / 2; \
            if (v[mid] <= x) { \
                lo = mid + 1; \
            } else { \
                hi = mid; \
            } \
        } \
        return lo; \
    }

MORFO_UPPER_BOUND_DEFINE(int, int)
MORFO_UPPER_BOUND_DEFINE(long, long)
MORFO_UPPER_BOUND_DEFINE(longlong, long long)
MORFO_UPPER_BOUND_DEFINE(double, double)
MORFO_UPPER_BOUND_DEFINE(float, float)
MORFO_UPPER_BOUND_DEFINE(char, char)
