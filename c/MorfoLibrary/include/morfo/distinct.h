#ifndef MORFO_DISTINCT_H
#define MORFO_DISTINCT_H

#include <stddef.h>

/*
 * Removes every duplicate from the first `n` values of `v`, wherever it
 * sits, keeping the **first** occurrence of each value in the array's
 * own order, and returns the new length: {1, 2, 1, 1, 3} becomes
 * {1, 2, 3} and 3. The values past the new length are unspecified, as
 * morfo_unique leaves them. An empty array gives 0.
 *
 * The order-preserving counterpart of morfo_unique, which merges only
 * neighbours: sorting first and then morfo_unique also removes every
 * duplicate, but hands the values back sorted rather than in the order
 * they came. The two keep apart under two names because the hosts keep
 * them apart — Java's and C#'s `distinct` against std::unique.
 *
 * In place, unlike the other ports, which hand back a new sequence: C
 * has no allocation of its own to return, and the length is what
 * morfo_unique already returns.
 *
 * Sameness is C's own ==, so a NaN equals nothing, itself included, and
 * every NaN stays; 0.0 and -0.0 are equal, and the first of them stays.
 *
 * O(n log n): C has no hash set, so this sorts an array of indices by
 * value (ties by position), keeps the first index of each run of equal
 * values, puts the kept indices back in order and compacts. That is one
 * allocation of `n` indices, freed before this returns — the caller
 * inherits nothing. The index sort is a heapsort written here rather
 * than qsort, since qsort's comparator cannot see `v`; it orders a NaN
 * after every number, so the order stays total and nothing is left to an
 * inconsistent comparator.
 *
 * Prefer the morfo_distinct(v, n) macro below over calling these
 * directly.
 */
[[nodiscard]] size_t morfo_distinct_int(int *v, size_t n);
[[nodiscard]] size_t morfo_distinct_long(long *v, size_t n);
[[nodiscard]] size_t morfo_distinct_longlong(long long *v, size_t n);
[[nodiscard]] size_t morfo_distinct_double(double *v, size_t n);
[[nodiscard]] size_t morfo_distinct_float(float *v, size_t n);

/*
 * Dispatches on the pointer type of `v`, which carries the element type.
 * No const arms — the call writes to `v`, same as morfo_unique:
 *
 *   size_t n;
 *   int *visits = morfo_readln(int, &n);
 *   n = morfo_distinct(visits, n);
 */
#define morfo_distinct(v, n) \
    (_Generic((v), \
        int *: morfo_distinct_int, \
        long *: morfo_distinct_long, \
        long long *: morfo_distinct_longlong, \
        double *: morfo_distinct_double, \
        float *: morfo_distinct_float \
    )((v), (n)))

#endif
