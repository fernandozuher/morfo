#ifndef MORFO_UPPER_BOUND_H
#define MORFO_UPPER_BOUND_H

#include <stddef.h>

/*
 * The first position in the first `n` values of `v` — which must be
 * sorted ascending — whose element is greater than `x`. That is the
 * insertion point which keeps `v` sorted and puts `x` after its equals.
 *
 * The result is an index in [0, n], never an element and never a
 * pointer: 0 for an empty array, `n` for a value at or above every
 * element. `v` is never written to.
 *
 * The half-open range [morfo_lower_bound(v, n, x), morfo_upper_bound(v,
 * n, x)) is the run of elements equal to `x`; subtracting the one from
 * the other counts them without a second scan.
 *
 * Sorted ascending is a precondition, not a check. O(log n) comparisons,
 * no allocation, and the same lo + (hi - lo) / 2 midpoint morfo_lower_bound
 * uses, for the same overflow reason.
 *
 * Prefer the morfo_upper_bound(v, n, x) macro below over calling these
 * directly.
 */
size_t morfo_upper_bound_int(const int *v, size_t n, int x);
size_t morfo_upper_bound_long(const long *v, size_t n, long x);
size_t morfo_upper_bound_longlong(const long long *v, size_t n, long long x);
size_t morfo_upper_bound_double(const double *v, size_t n, double x);
size_t morfo_upper_bound_float(const float *v, size_t n, float x);
size_t morfo_upper_bound_char(const char *v, size_t n, char x);

/*
 * Dispatches on the pointer type of `v`, which carries the element type:
 *
 *   size_t n;
 *   int *arr = morfo_readln(int, &n);
 *   morfo_sort(arr, n);
 *   size_t tens = morfo_upper_bound(arr, n, 10) - morfo_lower_bound(arr, n, 10);
 *
 * Every type is listed twice, once as `T *` and once as `const T *`, so
 * that searching a const array compiles.
 */
#define morfo_upper_bound(v, n, x) \
    (_Generic((v), \
        int *: morfo_upper_bound_int, \
        const int *: morfo_upper_bound_int, \
        long *: morfo_upper_bound_long, \
        const long *: morfo_upper_bound_long, \
        long long *: morfo_upper_bound_longlong, \
        const long long *: morfo_upper_bound_longlong, \
        double *: morfo_upper_bound_double, \
        const double *: morfo_upper_bound_double, \
        float *: morfo_upper_bound_float, \
        const float *: morfo_upper_bound_float, \
        char *: morfo_upper_bound_char, \
        const char *: morfo_upper_bound_char \
    )((v), (n), (x)))

#endif
