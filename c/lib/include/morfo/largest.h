#ifndef MORFO_LARGEST_H
#define MORFO_LARGEST_H

#include <stddef.h>

/*
 * The `k` largest of the first `n` values of `v`, written into `out` in
 * **descending** order: morfo_smallest from the other end, and the same
 * contract in every other respect (morfo/smallest.h). It returns the
 * count written, `k` or `n` when `k` is larger; `k == 0` writes nothing;
 * `v` is never written to, the selection running on a copy of `n`
 * elements that is freed before the call returns, and on `out` itself
 * where `k >= n`.
 *
 * morfo_nth_element at `n - k` on the copy, morfo_sort of the `k` kept,
 * and the run turned round. O(n + k log k) comparisons on average. Which
 * of several equal elements at the boundary is kept is unspecified.
 *
 * Prefer the morfo_largest(v, n, k, out) macro below over calling these
 * directly.
 */
size_t morfo_largest_int(const int *v, size_t n, size_t k, int *out);
size_t morfo_largest_long(const long *v, size_t n, size_t k, long *out);
size_t morfo_largest_longlong(const long long *v, size_t n, size_t k, long long *out);
size_t morfo_largest_double(const double *v, size_t n, size_t k, double *out);
size_t morfo_largest_float(const float *v, size_t n, size_t k, float *out);

/*
 * Dispatches on the pointer type of `v`, which carries the element type;
 * `out` has to hold the same type:
 *
 *   size_t n;
 *   int *scores = morfo_readln(int, &n);
 *   int podium[3];
 *   size_t placed = morfo_largest(scores, n, 3, podium);
 *
 * Every type is listed twice, once as `T *` and once as `const T *`, so
 * that a const array compiles — `out` is written to and is never const.
 */
#define morfo_largest(v, n, k, out) \
    (_Generic((v), \
        int *: morfo_largest_int, \
        const int *: morfo_largest_int, \
        long *: morfo_largest_long, \
        const long *: morfo_largest_long, \
        long long *: morfo_largest_longlong, \
        const long long *: morfo_largest_longlong, \
        double *: morfo_largest_double, \
        const double *: morfo_largest_double, \
        float *: morfo_largest_float, \
        const float *: morfo_largest_float \
    )((v), (n), (k), (out)))

#endif
