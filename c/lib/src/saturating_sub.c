#include "morfo/saturating_sub.h"

#include <limits.h>
#include <stdckdint.h>

/* The bound is read off `b` the other way round from the addition: a
 * difference leaves the type upward only when what is taken away is
 * negative, and downward only when it is positive. */
#define MORFO_SATURATING_SUB_SIGNED(suffix, T, highest, lowest) \
    T morfo_saturating_sub_##suffix(T a, T b) { \
        T result; \
        if (!ckd_sub(&result, a, b)) { \
            return result; \
        } \
        return b < 0 ? (highest) : (lowest); \
    }

/* An unsigned difference has one way out of the type, and it is the one
 * that silently produces a huge number when it is not caught. */
#define MORFO_SATURATING_SUB_UNSIGNED(suffix, T) \
    T morfo_saturating_sub_##suffix(T a, T b) { \
        T result; \
        if (!ckd_sub(&result, a, b)) { \
            return result; \
        } \
        return 0; \
    }

MORFO_SATURATING_SUB_SIGNED(int, int, INT_MAX, INT_MIN)
MORFO_SATURATING_SUB_SIGNED(long, long, LONG_MAX, LONG_MIN)
MORFO_SATURATING_SUB_SIGNED(longlong, long long, LLONG_MAX, LLONG_MIN)
MORFO_SATURATING_SUB_UNSIGNED(uint, unsigned int)
MORFO_SATURATING_SUB_UNSIGNED(ulong, unsigned long)
MORFO_SATURATING_SUB_UNSIGNED(ulonglong, unsigned long long)
