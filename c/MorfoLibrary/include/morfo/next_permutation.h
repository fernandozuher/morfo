#ifndef MORFO_NEXT_PERMUTATION_H
#define MORFO_NEXT_PERMUTATION_H

#include <stddef.h>

/*
 * Rearranges the first `n` values of `v` into the next arrangement in
 * lexicographic order, in place, and reports whether there was one.
 *
 * When there is not — the array is already the last arrangement, its
 * values descending — it is left wrapped around to the first, ascending,
 * and the result is false. That is what makes the loop terminate and
 * still visit every arrangement exactly once:
 *
 *   morfo_sort(arr, n);
 *   do {
 *       morfo_println(arr, n);
 *   } while (morfo_next_permutation(arr, n));
 *
 * An empty array and a single element have no next arrangement: false,
 * and nothing is touched. Duplicates are handled — the walk visits the
 * distinct arrangements, each once, so 1 1 2 has three and not six.
 *
 * Ordering is C's own <, and there is no comparator arm. Amortized O(1)
 * swaps per call, O(n) worst case, no allocation.
 *
 * This is the in-place step, not a generator: it advances one
 * arrangement inside a loop the caller already has. The two enumerating
 * functions of this module, combinations and permutations, stay deferred
 * in the C port — handing back C(n, r) arrays means either a jagged
 * allocation the caller has to free or a visitor callback, and neither
 * is a shape anything else here takes.
 *
 * Prefer the morfo_next_permutation(v, n) macro below over calling these
 * directly.
 */
bool morfo_next_permutation_int(int *v, size_t n);
bool morfo_next_permutation_long(long *v, size_t n);
bool morfo_next_permutation_longlong(long long *v, size_t n);
bool morfo_next_permutation_double(double *v, size_t n);
bool morfo_next_permutation_float(float *v, size_t n);
bool morfo_next_permutation_char(char *v, size_t n);

/*
 * Dispatches on the pointer type of `v`, which carries the element type.
 * No const arms — the rearrangement writes to `v`, same as morfo_sort.
 */
#define morfo_next_permutation(v, n) \
    (_Generic((v), \
        int *: morfo_next_permutation_int, \
        long *: morfo_next_permutation_long, \
        long long *: morfo_next_permutation_longlong, \
        double *: morfo_next_permutation_double, \
        float *: morfo_next_permutation_float, \
        char *: morfo_next_permutation_char \
    )((v), (n)))

#endif
