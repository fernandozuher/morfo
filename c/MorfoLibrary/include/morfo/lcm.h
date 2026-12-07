#ifndef MORFO_LCM_H
#define MORFO_LCM_H

#include <stddef.h>

/*
 * Folds the least common multiple over the first `n` values of `v`.
 * Integer arms only, like morfo_gcd. An empty array (n == 0) gives 1,
 * the fold's identity (lcm(1, x) = x); any 0 in `v` makes the result 0;
 * `v` is never written to. The result is never negative.
 *
 * Each step divides by the gcd before multiplying (a / g * b), keeping
 * the intermediate as small as the math allows — but the true lcm itself
 * can leave the element type, and then the result wraps. The wrap is
 * defined, not undefined behaviour (the step goes through C23's ckd_mul),
 * and it is what the Go, Java, C# and Rust ports do at the same point,
 * so a fold that leaves the range gives a wrong number rather than a
 * crash. Sizing the element type is the caller's job, exactly as it is
 * for the widest morfo_sum form.
 *
 * Prefer the morfo_lcm(v, n) macro below over calling these directly.
 */
int morfo_lcm_int(const int *v, size_t n);
long morfo_lcm_long(const long *v, size_t n);
long long morfo_lcm_longlong(const long long *v, size_t n);

/*
 * Dispatches on the pointer type of `v`, which carries the element type:
 *
 *   size_t n;
 *   int *a = morfo_readln(int, &n);
 *   int lcm_of_a = morfo_lcm(a, n);
 *
 * Every type is listed twice, once as `T *` and once as `const T *`, so
 * that folding a const array compiles.
 */
#define morfo_lcm(v, n) \
    (_Generic((v), \
        int *: morfo_lcm_int, \
        const int *: morfo_lcm_int, \
        long *: morfo_lcm_long, \
        const long *: morfo_lcm_long, \
        long long *: morfo_lcm_longlong, \
        const long long *: morfo_lcm_longlong \
    )((v), (n)))

#endif
