#ifndef MORFO_LOWER_BOUND_H
#define MORFO_LOWER_BOUND_H

#include <stddef.h>

/*
 * The first position in the first `n` values of `v` — which must be
 * sorted ascending — whose element is not less than `x`. That is the
 * insertion point which keeps `v` sorted and puts `x` before its equals.
 *
 * The result is an index in [0, n], never an element and never a
 * pointer: 0 for an empty array or a value below every element, `n` for
 * a value above every one of them. `v` is never written to.
 *
 * With morfo_upper_bound it brackets the run of elements equal to `x`:
 * [morfo_lower_bound(v, n, x), morfo_upper_bound(v, n, x)) is exactly
 * that run, and the difference between the two is how many there are.
 *
 * Sorted ascending is a precondition, not a check — an unsorted array
 * gives an unspecified index rather than a crash. O(log n) comparisons,
 * no allocation. The midpoint is lo + (hi - lo) / 2 and not the usual
 * (lo + hi) / 2, whose sum overflows once the array is large.
 *
 * What this has over bsearch is an answer when the value is absent:
 * bsearch reports NULL, from which an insertion point cannot be
 * recovered, and it wants a comparator function per type besides.
 *
 * Prefer the morfo_lower_bound(v, n, x) macro below over calling these
 * directly.
 */
size_t morfo_lower_bound_int(const int *v, size_t n, int x);
size_t morfo_lower_bound_long(const long *v, size_t n, long x);
size_t morfo_lower_bound_longlong(const long long *v, size_t n, long long x);
size_t morfo_lower_bound_double(const double *v, size_t n, double x);
size_t morfo_lower_bound_float(const float *v, size_t n, float x);
size_t morfo_lower_bound_char(const char *v, size_t n, char x);

/*
 * Dispatches on the pointer type of `v`, which carries the element type:
 *
 *   size_t n;
 *   int *arr = morfo_readln(int, &n);
 *   morfo_sort(arr, n);
 *   size_t first_ten = morfo_lower_bound(arr, n, 10);
 *
 * Every type is listed twice, once as `T *` and once as `const T *`, so
 * that searching a const array compiles.
 */
#define morfo_lower_bound(v, n, x) \
    (_Generic((v), \
        int *: morfo_lower_bound_int, \
        const int *: morfo_lower_bound_int, \
        long *: morfo_lower_bound_long, \
        const long *: morfo_lower_bound_long, \
        long long *: morfo_lower_bound_longlong, \
        const long long *: morfo_lower_bound_longlong, \
        double *: morfo_lower_bound_double, \
        const double *: morfo_lower_bound_double, \
        float *: morfo_lower_bound_float, \
        const float *: morfo_lower_bound_float, \
        char *: morfo_lower_bound_char, \
        const char *: morfo_lower_bound_char \
    )((v), (n), (x)))

#endif
