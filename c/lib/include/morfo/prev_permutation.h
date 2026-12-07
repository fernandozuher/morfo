#ifndef MORFO_PREV_PERMUTATION_H
#define MORFO_PREV_PERMUTATION_H

#include <stddef.h>

/*
 * Rearranges the first `n` values of `v` into the previous arrangement
 * in lexicographic order, in place, and reports whether there was one.
 *
 * When there is not — the array is already the first arrangement, its
 * values ascending — it is left wrapped around to the last, descending,
 * and the result is false. morfo_next_permutation's mirror in every
 * respect, including that pairing of a wrap with a false, which is what
 * lets a do-while walk the arrangements backwards and stop.
 *
 * An empty array and a single element have no previous arrangement:
 * false, and nothing is touched. Duplicates are handled. Ordering is C's
 * own <, no comparator arm. Amortized O(1) swaps per call, O(n) worst
 * case, no allocation.
 *
 * Prefer the morfo_prev_permutation(v, n) macro below over calling these
 * directly.
 */
bool morfo_prev_permutation_int(int *v, size_t n);
bool morfo_prev_permutation_long(long *v, size_t n);
bool morfo_prev_permutation_longlong(long long *v, size_t n);
bool morfo_prev_permutation_double(double *v, size_t n);
bool morfo_prev_permutation_float(float *v, size_t n);
bool morfo_prev_permutation_char(char *v, size_t n);

/*
 * Dispatches on the pointer type of `v`, which carries the element type.
 * No const arms — the rearrangement writes to `v`, same as morfo_sort.
 */
#define morfo_prev_permutation(v, n) \
    (_Generic((v), \
        int *: morfo_prev_permutation_int, \
        long *: morfo_prev_permutation_long, \
        long long *: morfo_prev_permutation_longlong, \
        double *: morfo_prev_permutation_double, \
        float *: morfo_prev_permutation_float, \
        char *: morfo_prev_permutation_char \
    )((v), (n)))

#endif
