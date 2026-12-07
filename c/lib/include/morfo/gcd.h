#ifndef MORFO_GCD_H
#define MORFO_GCD_H

#include <stddef.h>

/*
 * Folds the greatest common divisor over the first `n` values of `v`.
 * Integer arms only — divisibility is an integer notion. An empty array
 * (n == 0) gives 0, the fold's identity (gcd(0, x) = x); `v` is never
 * written to.
 *
 * The result is never negative — gcd of {-4, 6} is 2 — except for the
 * one value with no non-negative absolute: an array reducing to
 * INT_MIN/LONG_MIN/LLONG_MIN keeps it, negation being undefined there.
 *
 * Stops reading at the first prefix whose gcd is 1: nothing divides 1
 * but itself, so no later element can change the answer.
 *
 * Prefer the morfo_gcd(v, n) macro below over calling these directly.
 */
int morfo_gcd_int(const int *v, size_t n);
long morfo_gcd_long(const long *v, size_t n);
long long morfo_gcd_longlong(const long long *v, size_t n);

/*
 * Dispatches on the pointer type of `v`, which carries the element type:
 *
 *   size_t n;
 *   int *b = morfo_readln(int, &n);
 *   int gcd_of_b = morfo_gcd(b, n);
 *
 * Every type is listed twice, once as `T *` and once as `const T *`, so
 * that folding a const array compiles.
 */
#define morfo_gcd(v, n) \
    (_Generic((v), \
        int *: morfo_gcd_int, \
        const int *: morfo_gcd_int, \
        long *: morfo_gcd_long, \
        const long *: morfo_gcd_long, \
        long long *: morfo_gcd_longlong, \
        const long long *: morfo_gcd_longlong \
    )((v), (n)))

#endif
