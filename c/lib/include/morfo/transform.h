#ifndef MORFO_TRANSFORM_H
#define MORFO_TRANSFORM_H

#include <stddef.h>

/*
 * Applies `f` to each of the first `n` values of `v`, in place, and
 * returns `v` so the call can be chained. The in-place sibling of a map:
 * the element type does not change, and no second array is allocated.
 *
 * Front to back, so a function which reads the array sees the elements
 * it has already written. An empty array (n == 0) is returned unchanged.
 * O(n) calls to `f`.
 *
 * Prefer the morfo_transform(v, n, f) macro below over calling these
 * directly.
 */
int *morfo_transform_int(int *v, size_t n, int (*f)(int));
long *morfo_transform_long(long *v, size_t n, long (*f)(long));
long long *morfo_transform_longlong(long long *v, size_t n, long long (*f)(long long));
double *morfo_transform_double(double *v, size_t n, double (*f)(double));
float *morfo_transform_float(float *v, size_t n, float (*f)(float));
char *morfo_transform_char(char *v, size_t n, char (*f)(char));

/*
 * Dispatches on the pointer type of `v`, which carries the element type.
 * No const arms, unlike morfo_count_if's dispatch — transforming writes
 * to `v`, so a const array is invalid here to begin with, same as
 * morfo_sort.
 *
 *   static int doubled(int x) { return x * 2; }
 *   ...
 *   size_t n;
 *   int *arr = morfo_readln(int, &n);
 *   morfo_transform(arr, n, doubled);
 */
#define morfo_transform(v, n, f) \
    (_Generic((v), \
        int *: morfo_transform_int, \
        long *: morfo_transform_long, \
        long long *: morfo_transform_longlong, \
        double *: morfo_transform_double, \
        float *: morfo_transform_float, \
        char *: morfo_transform_char \
    )((v), (n), (f)))

#endif
