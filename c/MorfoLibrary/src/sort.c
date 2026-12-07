#include "morfo/sort.h"

#include <assert.h>
#include <math.h>
#include <stdlib.h>

/* (x > y) - (x < y): -1, 0 or 1 with no subtraction, so no overflow.
 *
 * In the float arms a NaN goes after every number. Left to `>` and `<` alone
 * it compares equal to everything, which is not a consistent order, and
 * qsort's behaviour with one is undefined. */
#define MORFO_SORT_NEVER_NAN(x) ((void) (x), false)

#define MORFO_SORT_DEFINE(suffix, T, IS_NAN) \
    static int morfo_sort_cmp_##suffix(const void *a, const void *b) { \
        T x = *(const T *) a; \
        T y = *(const T *) b; \
        const bool x_nan = IS_NAN(x); \
        const bool y_nan = IS_NAN(y); \
        if (x_nan || y_nan) { \
            return (int) x_nan - (int) y_nan; \
        } \
        return (x > y) - (x < y); \
    } \
    void morfo_sort_##suffix(T *v, size_t n) { \
        assert(n == 0 || v != nullptr); \
        qsort(v, n, sizeof(T), morfo_sort_cmp_##suffix); \
    }

MORFO_SORT_DEFINE(int, int, MORFO_SORT_NEVER_NAN)
MORFO_SORT_DEFINE(long, long, MORFO_SORT_NEVER_NAN)
MORFO_SORT_DEFINE(longlong, long long, MORFO_SORT_NEVER_NAN)
MORFO_SORT_DEFINE(double, double, isnan)
MORFO_SORT_DEFINE(float, float, isnan)
