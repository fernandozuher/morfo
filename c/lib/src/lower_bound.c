#include "morfo/lower_bound.h"

#include <assert.h>

/* lo + (hi - lo) / 2, never (lo + hi) / 2: the sum of two indices into a
 * large array overflows, and the wrong midpoint is a wrong answer rather
 * than a crash, which is the hard kind of bug. */
#define MORFO_LOWER_BOUND_DEFINE(suffix, T) \
    size_t morfo_lower_bound_##suffix(const T *v, size_t n, T x) { \
        assert(n == 0 || v != nullptr); \
        size_t lo = 0; \
        size_t hi = n; \
        while (lo < hi) { \
            size_t mid = lo + (hi - lo) / 2; \
            if (v[mid] < x) { \
                lo = mid + 1; \
            } else { \
                hi = mid; \
            } \
        } \
        return lo; \
    }

MORFO_LOWER_BOUND_DEFINE(int, int)
MORFO_LOWER_BOUND_DEFINE(long, long)
MORFO_LOWER_BOUND_DEFINE(longlong, long long)
MORFO_LOWER_BOUND_DEFINE(double, double)
MORFO_LOWER_BOUND_DEFINE(float, float)
MORFO_LOWER_BOUND_DEFINE(char, char)
