#ifndef MORFO_MERGE_H
#define MORFO_MERGE_H

#include <stddef.h>

/*
 * Merges the first `n` values of `a` and the first `m` values of `b`,
 * both **already sorted ascending**, into `out` as one sorted run, and
 * returns `n + m`, the count written. `out` is the caller's buffer, of
 * room for `n + m`, so this allocates nothing and there is nothing to
 * free; neither input is written to, and `out` must not overlap them.
 * Two empty arrays write nothing and give 0.
 *
 * Stable: of two equal elements, the one from `a` comes first, as
 * std::merge gives them — an element of `b` is taken only when it is
 * strictly less than the next of `a`. Sorted input is a precondition,
 * not a check: an unsorted array gives an unspecified order, never a
 * read or a write outside the three arrays, since every step is bounded
 * by index. Comparison is C's own <, so where a NaN takes part the order
 * is unspecified.
 *
 * O(n + m) comparisons. What this has over the fold it replaces —
 * copying both into one buffer and calling morfo_sort — is the cost:
 * that is O((n + m) log (n + m)) for a linear job, and qsort is not
 * stable, so equal elements lose the order the two inputs gave them.
 *
 * Prefer the morfo_merge(a, n, b, m, out) macro below over calling these
 * directly.
 */
size_t morfo_merge_int(const int *a, size_t n, const int *b, size_t m, int *out);
size_t morfo_merge_long(const long *a, size_t n, const long *b, size_t m, long *out);
size_t morfo_merge_longlong(const long long *a, size_t n, const long long *b, size_t m,
                            long long *out);
size_t morfo_merge_double(const double *a, size_t n, const double *b, size_t m, double *out);
size_t morfo_merge_float(const float *a, size_t n, const float *b, size_t m, float *out);

/*
 * Dispatches on the pointer type of `a`, which carries the element type;
 * `b` and `out` have to hold the same type:
 *
 *   int a[] = {1, 4, 6};
 *   int b[] = {2, 3, 5};
 *   int out[6];
 *   size_t len = morfo_merge(a, 3, b, 3, out);
 *
 * The arms are morfo_sort's types, each listed twice, once as `T *` and
 * once as `const T *`, so that merging const arrays compiles — `out` is
 * written to and is never const.
 */
#define morfo_merge(a, n, b, m, out) \
    (_Generic((a), \
        int *: morfo_merge_int, \
        const int *: morfo_merge_int, \
        long *: morfo_merge_long, \
        const long *: morfo_merge_long, \
        long long *: morfo_merge_longlong, \
        const long long *: morfo_merge_longlong, \
        double *: morfo_merge_double, \
        const double *: morfo_merge_double, \
        float *: morfo_merge_float, \
        const float *: morfo_merge_float \
    )((a), (n), (b), (m), (out)))

#endif
