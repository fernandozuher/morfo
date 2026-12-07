#ifndef MORFO_SMALLEST_H
#define MORFO_SMALLEST_H

#include <stddef.h>

/*
 * The `k` smallest of the first `n` values of `v`, written into `out` in
 * **ascending** order — the top of a ranking without sorting the rest.
 * It returns the count written, which is `k`, or `n` when `k` is larger:
 * asking for more than there are gives every element, sorted, the answer
 * Python's heapq.nsmallest and Ruby's min(k) give rather than an error.
 * `k == 0` writes nothing. `out` is the caller's buffer, of room for `k` (or `n`,
 * when that is less), and must not overlap `v`.
 *
 * **`v` is never written to**: the selection runs on a copy. That copy
 * is the one allocation, of `n` elements, freed before the call returns
 * — the caller inherits nothing. Where `k >= n` the copy is `out` itself
 * and nothing is allocated at all.
 *
 * The algorithm is the one the docs settle: the copy, morfo_nth_element
 * on it at `k`, then morfo_sort of the `k` kept. O(n + k log k)
 * comparisons on average. Which of several equal elements at the
 * boundary is kept is unspecified, and is invisible except between 0.0
 * and -0.0. Where a NaN takes part the order is
 * unspecified, as for morfo_nth_element.
 *
 * What this has over the fold it replaces — sort the whole array, read
 * the front — is the cost, O(n log n) for a question about k elements,
 * and the input: sorting in place to read the top three rearranges the
 * caller's data on the way.
 *
 * morfo_largest, in morfo/largest.h, is the same call from the other
 * end. Prefer the morfo_smallest(v, n, k, out) macro below over calling
 * these directly.
 */
size_t morfo_smallest_int(const int *v, size_t n, size_t k, int *out);
size_t morfo_smallest_long(const long *v, size_t n, size_t k, long *out);
size_t morfo_smallest_longlong(const long long *v, size_t n, size_t k, long long *out);
size_t morfo_smallest_double(const double *v, size_t n, size_t k, double *out);
size_t morfo_smallest_float(const float *v, size_t n, size_t k, float *out);

/*
 * Dispatches on the pointer type of `v`, which carries the element type;
 * `out` has to hold the same type:
 *
 *   size_t n;
 *   int *times = morfo_readln(int, &n);
 *   int fastest[3];
 *   size_t placed = morfo_smallest(times, n, 3, fastest);
 *
 * The arms are morfo_nth_element's types, each listed twice, once as
 * `T *` and once as `const T *`, so that a const array compiles — `out`
 * is written to and is never const.
 */
#define morfo_smallest(v, n, k, out) \
    (_Generic((v), \
        int *: morfo_smallest_int, \
        const int *: morfo_smallest_int, \
        long *: morfo_smallest_long, \
        const long *: morfo_smallest_long, \
        long long *: morfo_smallest_longlong, \
        const long long *: morfo_smallest_longlong, \
        double *: morfo_smallest_double, \
        const double *: morfo_smallest_double, \
        float *: morfo_smallest_float, \
        const float *: morfo_smallest_float \
    )((v), (n), (k), (out)))

#endif
