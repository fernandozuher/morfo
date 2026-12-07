#include "morfo/gcd.h"

#include <assert.h>
#include <limits.h>

/* Two guards keep this defined at the type's minimum. The `b != -1` one
 * is the load-bearing one: `min % -1` overflows the divide instruction
 * and raises SIGFPE, even though the mathematical remainder is 0, so the
 * 0 is supplied directly. The `a != min` one keeps the negation defined:
 * -INT_MIN is undefined behaviour, so an array whose gcd is the type's
 * minimum returns it un-negated, as the header documents. */
#define MORFO_GCD_DEFINE(suffix, T, min) \
    static T morfo_gcd2_##suffix(T a, T b) { \
        while (b != 0) { \
            T r = b == -1 ? 0 : a % b; \
            a = b; \
            b = r; \
        } \
        return a < 0 && a != (min) ? -a : a; \
    } \
    T morfo_gcd_##suffix(const T *v, size_t n) { \
        assert(n == 0 || v != nullptr); \
        T acc = 0; \
        for (size_t i = 0; i < n; i++) { \
            acc = morfo_gcd2_##suffix(acc, v[i]); \
            /* Nothing divides 1 but itself, so the rest cannot move it. */ \
            if (acc == 1) { \
                return 1; \
            } \
        } \
        return acc; \
    }

MORFO_GCD_DEFINE(int, int, INT_MIN)
MORFO_GCD_DEFINE(long, long, LONG_MIN)
MORFO_GCD_DEFINE(longlong, long long, LLONG_MIN)
