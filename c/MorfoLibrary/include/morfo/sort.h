#ifndef MORFO_SORT_H
#define MORFO_SORT_H

#include <stddef.h>

/*
 * Sorts the first `n` values of `v` in place, ascending. qsort with the
 * comparator, element size and casts already filled in — including the
 * comparator the caller would otherwise get wrong: the idiomatic
 * `*(int *)a - *(int *)b` overflows for operands more than INT_MAX
 * apart, so these compare with < and > instead. In the double and float
 * arms a NaN sorts after every number, infinity included.
 *
 * Prefer the morfo_sort(v, n) macro below over calling these directly.
 */
void morfo_sort_int(int *v, size_t n);
void morfo_sort_long(long *v, size_t n);
void morfo_sort_longlong(long long *v, size_t n);
void morfo_sort_double(double *v, size_t n);
void morfo_sort_float(float *v, size_t n);

/*
 * Dispatches on the pointer type of `v`, which carries the element type.
 * No const arms, unlike morfo_count's dispatch — sorting writes to `v`,
 * so a const array is invalid here to begin with, same as morfo_read_n.
 *
 *   size_t n;
 *   int *arr = morfo_readln(int, &n);
 *   morfo_sort(arr, n);
 */
#define morfo_sort(v, n) \
    (_Generic((v), \
        int *: morfo_sort_int, \
        long *: morfo_sort_long, \
        long long *: morfo_sort_longlong, \
        double *: morfo_sort_double, \
        float *: morfo_sort_float \
    )((v), (n)))

#endif
