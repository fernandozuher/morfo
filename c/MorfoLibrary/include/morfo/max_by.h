#ifndef MORFO_MAX_BY_H
#define MORFO_MAX_BY_H

#include <stddef.h>

/*
 * The largest of the first `n` values of `v` **by `cmp`** rather than by
 * the values themselves. `cmp(a, b)` reports a number that is negative
 * when a comes first, 0 when they tie and positive when b comes first —
 * qsort's convention, which morfo_sort already supplies for the plain
 * ordering.
 *
 * `n` must be greater than 0, as it must for morfo_max: an empty array
 * has no maximum, and C has no Option to say so with. Ties go to the
 * **first** of the equal elements, so the result is stable. `v` is never
 * written to. O(n) comparisons, no allocation.
 *
 * A comparator and not a key function, unlike the ports with closures: C
 * has no way to build a key from a captured value, and a key mapping an
 * element to another element of its own type would be less general than
 * the comparator that is one line longer to write.
 *
 * Prefer the morfo_max_by(v, n, cmp) macro below over calling these
 * directly.
 */
int morfo_max_by_int(const int *v, size_t n, int (*cmp)(int, int));
long morfo_max_by_long(const long *v, size_t n, int (*cmp)(long, long));
long long morfo_max_by_longlong(const long long *v, size_t n, int (*cmp)(long long, long long));
double morfo_max_by_double(const double *v, size_t n, int (*cmp)(double, double));
float morfo_max_by_float(const float *v, size_t n, int (*cmp)(float, float));
char morfo_max_by_char(const char *v, size_t n, int (*cmp)(char, char));

/*
 * Dispatches on the pointer type of `v`, which carries the element type:
 *
 *   static int by_distance_from_ten(int a, int b) {
 *       int da = abs(a - 10), db = abs(b - 10);
 *       return (da > db) - (da < db);
 *   }
 *   ...
 *   size_t n;
 *   int *arr = morfo_readln(int, &n);
 *   int furthest = morfo_max_by(arr, n, by_distance_from_ten);
 *
 * Every type is listed twice, once as `T *` and once as `const T *`, so
 * that folding a const array compiles.
 */
#define morfo_max_by(v, n, cmp) \
    (_Generic((v), \
        int *: morfo_max_by_int, \
        const int *: morfo_max_by_int, \
        long *: morfo_max_by_long, \
        const long *: morfo_max_by_long, \
        long long *: morfo_max_by_longlong, \
        const long long *: morfo_max_by_longlong, \
        double *: morfo_max_by_double, \
        const double *: morfo_max_by_double, \
        float *: morfo_max_by_float, \
        const float *: morfo_max_by_float, \
        char *: morfo_max_by_char, \
        const char *: morfo_max_by_char \
    )((v), (n), (cmp)))

#endif
