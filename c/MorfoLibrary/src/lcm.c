#include "morfo/lcm.h"

#include <assert.h>
#include <limits.h>
#include <stdckdint.h>

/* The two guards in the gcd step are gcd.c's, for gcd.c's reasons: `min %
 * -1` raises SIGFPE despite a mathematical remainder of 0, and -min is
 * undefined.
 *
 * ckd_mul is what keeps the multiply itself defined. An lcm leaving the
 * element type is not an error here — "the lcm exceeds the range, so
 * nothing divides it" is an ordinary, correct path for the problems this
 * library is written for, and a caller that reaches it still wants an
 * answer rather than an abort. Plain `*` would be signed overflow, which
 * is undefined behaviour; ckd_mul wraps instead, matching what the Go,
 * Java, C# and Rust ports all do at the same point. The overflow flag is
 * therefore deliberately discarded. */
#define MORFO_LCM_DEFINE(suffix, T, min) \
    static T morfo_lcm_gcd2_##suffix(T a, T b) { \
        while (b != 0) { \
            T r = b == -1 ? 0 : a % b; \
            a = b; \
            b = r; \
        } \
        return a < 0 && a != (min) ? -a : a; \
    } \
    T morfo_lcm_##suffix(const T *v, size_t n) { \
        assert(n == 0 || v != nullptr); \
        T acc = 1; \
        for (size_t i = 0; i < n; i++) { \
            if (v[i] == 0) { \
                return 0; \
            } \
            T m; \
            (void)ckd_mul(&m, acc / morfo_lcm_gcd2_##suffix(acc, v[i]), v[i]); \
            acc = m < 0 && m != (min) ? -m : m; \
        } \
        return acc; \
    }

MORFO_LCM_DEFINE(int, int, INT_MIN)
MORFO_LCM_DEFINE(long, long, LONG_MIN)
MORFO_LCM_DEFINE(longlong, long long, LLONG_MIN)
