#ifndef MORFO_MOD_POW_H
#define MORFO_MOD_POW_H

/*
 * `base` raised to `exp`, modulo `mod`, without ever building the power:
 * square and multiply, taking the remainder after every product.
 * O(log exp) multiplications, no allocation.
 *
 * The result is always in [0, mod). A negative `base` is reduced first,
 * so morfo_mod_pow(-2, 3, 5) is 2 — Python's answer, not the -3 that C's
 * own % would leave. `exp == 0` gives 1 % mod: 1, or 0 when `mod` is 1.
 *
 * **Preconditions: `mod >= 1` and `exp >= 0`**, asserted in debug builds
 * and undefined otherwise, as morfo_max is on an empty array. A negative
 * exponent would be a modular inverse, which is not this operation.
 *
 * **No product ever overflows**, for any `mod` the type holds: every
 * multiplication is taken in twice the width — unsigned _BitInt(128) — before
 * the remainder brings it back. That is what this has over the loop the
 * caller would otherwise write: `r = r * b % m` in a `long long` is right
 * only while m² fits in 63 bits, so the contest moduli 10⁹+7 and 998244353
 * pass and a 64-bit hash modulus near 2⁶² silently does not.
 *
 * Integer arms only, the signed three: a power of a float has no
 * remainder worth the name.
 *
 * Prefer the morfo_mod_pow(base, exp, mod) macro below over calling
 * these directly.
 */
int morfo_mod_pow_int(int base, int exp, int mod);
long morfo_mod_pow_long(long base, long exp, long mod);
long long morfo_mod_pow_longlong(long long base, long long exp, long long mod);

/*
 * Dispatches on the type of `base`, and the result is in that type; `exp`
 * and `mod` convert to it, so give `base` the widest of the three types,
 * exactly as morfo_saturating_add wants its first operand:
 *
 *   long long a = 3, b = 200, m = 1000000007;
 *   long long r = morfo_mod_pow(a, b, m);
 *
 * Each argument is named once, so each is evaluated exactly once.
 */
#define morfo_mod_pow(base, exp, mod) \
    (_Generic((base), \
        int: morfo_mod_pow_int, \
        long: morfo_mod_pow_long, \
        long long: morfo_mod_pow_longlong \
    )((base), (exp), (mod)))

#endif
