#include "morfo/saturating_add.h"

#include <limits.h>
#include <stdckdint.h>

/* ckd_add reports the overflow instead of committing it, so nothing here
 * is ever undefined. Which bound to clamp at is read off `b`: a sum can
 * only leave the type upward when the addend is positive and downward
 * when it is negative, and an addend of 0 never overflows at all. */
#define MORFO_SATURATING_ADD_SIGNED(suffix, T, highest, lowest) \
    T morfo_saturating_add_##suffix(T a, T b) { \
        T result; \
        if (!ckd_add(&result, a, b)) { \
            return result; \
        } \
        return b > 0 ? (highest) : (lowest); \
    }

/* An unsigned sum has one way out of the type. */
#define MORFO_SATURATING_ADD_UNSIGNED(suffix, T, highest) \
    T morfo_saturating_add_##suffix(T a, T b) { \
        T result; \
        if (!ckd_add(&result, a, b)) { \
            return result; \
        } \
        return (highest); \
    }

MORFO_SATURATING_ADD_SIGNED(int, int, INT_MAX, INT_MIN)
MORFO_SATURATING_ADD_SIGNED(long, long, LONG_MAX, LONG_MIN)
MORFO_SATURATING_ADD_SIGNED(longlong, long long, LLONG_MAX, LLONG_MIN)
MORFO_SATURATING_ADD_UNSIGNED(uint, unsigned int, UINT_MAX)
MORFO_SATURATING_ADD_UNSIGNED(ulong, unsigned long, ULONG_MAX)
MORFO_SATURATING_ADD_UNSIGNED(ulonglong, unsigned long long, ULLONG_MAX)
