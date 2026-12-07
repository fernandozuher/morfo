#ifndef MORFO_MINMAX_H
#define MORFO_MINMAX_H

#include <stddef.h>

/*
 * The smallest and the largest of the first `n` values in `v`, together,
 * in one pass. `n` must be greater than 0 — as for morfo_max and
 * morfo_min, an empty array has no extremes and there is no value the
 * result could take to say so; `v` is never written to.
 *
 * Ties go to the **first** of the equal smallest and the **first** of the
 * equal largest, as morfo_max and morfo_min give them: the comparisons
 * are strict, so a later equal element never replaces an earlier one.
 * That is visible only where equal values can be told apart, which among
 * these arms means 0.0 against -0.0.
 *
 * Comparison is C's own < and >, so the float arms carry morfo_max's NaN
 * semantics: a NaN after the first element is skipped by both sides,
 * while a NaN at v[0] is returned as both, unchallenged.
 *
 * What this has over morfo_min and morfo_max called one after the other
 * is the single pass — the same answer on an array, and the one shape
 * that also suits a caller filling the array as it reads.
 * O(n) comparisons, no allocation.
 *
 * There is one struct per scalar arm, as morfo_counter has one entry per
 * arm, so `.min` and `.max` are the element's own type and need no tag to
 * read.
 *
 * Prefer the morfo_minmax(v, n) macro below over calling these directly.
 */
typedef struct {
    int min;
    int max;
} morfo_minmax_int;

typedef struct {
    long min;
    long max;
} morfo_minmax_long;

typedef struct {
    long long min;
    long long max;
} morfo_minmax_longlong;

typedef struct {
    double min;
    double max;
} morfo_minmax_double;

typedef struct {
    float min;
    float max;
} morfo_minmax_float;

morfo_minmax_int morfo_minmax_fold_int(const int *v, size_t n);
morfo_minmax_long morfo_minmax_fold_long(const long *v, size_t n);
morfo_minmax_longlong morfo_minmax_fold_longlong(const long long *v, size_t n);
morfo_minmax_double morfo_minmax_fold_double(const double *v, size_t n);
morfo_minmax_float morfo_minmax_fold_float(const float *v, size_t n);

/*
 * Dispatches on the pointer type of `v`, which carries the element type
 * and with it the struct the call returns:
 *
 *   size_t n;
 *   int *arr = morfo_readln(int, &n);
 *   morfo_minmax_int range = morfo_minmax(arr, n);
 *   printf("%d %d\n", range.min, range.max);
 *
 * The functions behind it are morfo_minmax_fold_<arm> rather than
 * morfo_minmax_<arm>, because the struct types already take those names.
 *
 * Every type is listed twice, once as `T *` and once as `const T *`, so
 * that a const array compiles.
 */
#define morfo_minmax(v, n) \
    (_Generic((v), \
        int *: morfo_minmax_fold_int, \
        const int *: morfo_minmax_fold_int, \
        long *: morfo_minmax_fold_long, \
        const long *: morfo_minmax_fold_long, \
        long long *: morfo_minmax_fold_longlong, \
        const long long *: morfo_minmax_fold_longlong, \
        double *: morfo_minmax_fold_double, \
        const double *: morfo_minmax_fold_double, \
        float *: morfo_minmax_fold_float, \
        const float *: morfo_minmax_fold_float \
    )((v), (n)))

#endif
