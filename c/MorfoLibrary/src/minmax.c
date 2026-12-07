#include "morfo/minmax.h"

#include <assert.h>

/* Strict comparisons on both sides keep the first of each run of equals.
 * The `else` is safe: an element strictly below the smallest so far
 * cannot also be strictly above the largest, the largest being at least
 * the smallest — and against a NaN both tests are false anyway. */
#define MORFO_MINMAX_DEFINE(suffix, T) \
    morfo_minmax_##suffix morfo_minmax_fold_##suffix(const T *v, size_t n) { \
        assert(n > 0 && v != nullptr); \
        morfo_minmax_##suffix range = {.min = v[0], .max = v[0]}; \
        for (size_t i = 1; i < n; i++) { \
            if (v[i] < range.min) { \
                range.min = v[i]; \
            } else if (v[i] > range.max) { \
                range.max = v[i]; \
            } \
        } \
        return range; \
    }

MORFO_MINMAX_DEFINE(int, int)
MORFO_MINMAX_DEFINE(long, long)
MORFO_MINMAX_DEFINE(longlong, long long)
MORFO_MINMAX_DEFINE(double, double)
MORFO_MINMAX_DEFINE(float, float)
