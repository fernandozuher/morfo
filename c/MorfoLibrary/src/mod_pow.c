#include "morfo/mod_pow.h"

#include <assert.h>
#include <limits.h>

/* C23's own 128-bit integer. An implementation need not go that wide;
 * GCC and Clang do on every 64-bit target the port builds on. */
static_assert(BITINT_MAXWIDTH >= 128, "morfo_mod_pow multiplies in 128 bits");
typedef unsigned _BitInt(128) morfo_u128;

/* The shared loop, in unsigned arithmetic once the base is reduced. Two
 * residues below `m` multiply to less than m², which fits 128 bits for
 * any 64-bit `m`, so the remainder is always of the exact product. */
static unsigned long long morfo_mod_pow_u64(unsigned long long b, unsigned long long e,
                                            unsigned long long m) {
    unsigned long long result = 1 % m;
    while (e > 0) {
        if (e & 1) {
            result = (unsigned long long) ((morfo_u128) result * b % m);
        }
        b = (unsigned long long) ((morfo_u128) b * b % m);
        e >>= 1;
    }
    return result;
}

/* `base % mod` lies in (-mod, mod) and is defined for every base, the
 * type's minimum included, since `mod` is at least 1 and never -1; adding
 * `mod` to a negative remainder cannot overflow. The result is below
 * `mod`, so it converts back to T exactly. */
#define MORFO_MOD_POW_DEFINE(suffix, T) \
    T morfo_mod_pow_##suffix(T base, T exp, T mod) { \
        assert(mod >= 1); \
        assert(exp >= 0); \
        T reduced = base % mod; \
        if (reduced < 0) { \
            reduced += mod; \
        } \
        return (T) morfo_mod_pow_u64((unsigned long long) reduced, (unsigned long long) exp, \
                                     (unsigned long long) mod); \
    }

MORFO_MOD_POW_DEFINE(int, int)
MORFO_MOD_POW_DEFINE(long, long)
MORFO_MOD_POW_DEFINE(longlong, long long)
