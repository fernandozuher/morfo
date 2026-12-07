#ifndef MORFO_MIN_BY_H
#define MORFO_MIN_BY_H

#include <stddef.h>

/*
 * The smallest of the first `n` values of `v` **by `cmp`** rather than
 * by the values themselves — morfo_max_by's mirror, and the same
 * qsort-shaped comparator: negative when a comes first, 0 for a tie,
 * positive when b does.
 *
 * `n` must be greater than 0, as it must for morfo_min. Ties go to the
 * **first** of the equal elements. `v` is never written to. O(n)
 * comparisons, no allocation.
 *
 * Prefer the morfo_min_by(v, n, cmp) macro below over calling these
 * directly.
 */
int morfo_min_by_int(const int *v, size_t n, int (*cmp)(int, int));
long morfo_min_by_long(const long *v, size_t n, int (*cmp)(long, long));
long long morfo_min_by_longlong(const long long *v, size_t n, int (*cmp)(long long, long long));
double morfo_min_by_double(const double *v, size_t n, int (*cmp)(double, double));
float morfo_min_by_float(const float *v, size_t n, int (*cmp)(float, float));
char morfo_min_by_char(const char *v, size_t n, int (*cmp)(char, char));

/*
 * Dispatches on the pointer type of `v`, which carries the element type:
 *
 *   size_t n;
 *   int *arr = morfo_readln(int, &n);
 *   int nearest = morfo_min_by(arr, n, by_distance_from_ten);
 *
 * Every type is listed twice, once as `T *` and once as `const T *`, so
 * that folding a const array compiles.
 */
#define morfo_min_by(v, n, cmp) \
    (_Generic((v), \
        int *: morfo_min_by_int, \
        const int *: morfo_min_by_int, \
        long *: morfo_min_by_long, \
        const long *: morfo_min_by_long, \
        long long *: morfo_min_by_longlong, \
        const long long *: morfo_min_by_longlong, \
        double *: morfo_min_by_double, \
        const double *: morfo_min_by_double, \
        float *: morfo_min_by_float, \
        const float *: morfo_min_by_float, \
        char *: morfo_min_by_char, \
        const char *: morfo_min_by_char \
    )((v), (n), (cmp)))

#endif
