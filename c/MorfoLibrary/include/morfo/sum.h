#ifndef MORFO_SUM_H
#define MORFO_SUM_H

#include <stddef.h>

/*
 * Adds `n` values from the array `v`. An empty array (n == 0) sums to 0;
 * `v` is never written to.
 *
 * The integer forms return `long long`, not the element type: signed
 * overflow is undefined behaviour in C, and an `int` accumulator would
 * hit it at input sizes this library's callers routinely have.
 * morfo_sum_longlong is the one form that cannot widen further, so
 * overflow there stays the caller's problem.
 *
 * The float forms return `double` and are summed exactly: the result is
 * the true sum rounded once, so 0.1, 0.2 and 0.3 sum to 0.6. A total past
 * the range of a double gives an infinity, as a plain loop does.
 *
 * Prefer the morfo_sum(v, n) macro below over calling these directly.
 */
long long morfo_sum_int(const int *v, size_t n);
long long morfo_sum_long(const long *v, size_t n);
long long morfo_sum_longlong(const long long *v, size_t n);
double morfo_sum_double(const double *v, size_t n);
double morfo_sum_float(const float *v, size_t n);

/*
 * Dispatches on the pointer type of `v`, which carries the element type:
 *
 *   int vec[5];
 *   morfo_read_n(vec, 5);
 *   long long total = morfo_sum(vec, 5);
 *
 * Every type is listed twice, once as `T *` and once as `const T *`, so
 * that summing a const array compiles.
 */
#define morfo_sum(v, n) \
    (_Generic((v), \
        int *: morfo_sum_int, \
        const int *: morfo_sum_int, \
        long *: morfo_sum_long, \
        const long *: morfo_sum_long, \
        long long *: morfo_sum_longlong, \
        const long long *: morfo_sum_longlong, \
        double *: morfo_sum_double, \
        const double *: morfo_sum_double, \
        float *: morfo_sum_float, \
        const float *: morfo_sum_float \
    )((v), (n)))

#endif
