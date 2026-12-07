#ifndef MORFO_NTH_ELEMENT_H
#define MORFO_NTH_ELEMENT_H

#include <stddef.h>

/*
 * Rearranges the first `n` values of `v` in place so that v[k] holds the
 * element a full ascending sort would put there, with nothing greater
 * before it and nothing smaller after it, and returns that element. The
 * two sides are each left in no particular order — which is what makes
 * this cheaper than sorting to read one position. The median is
 * morfo_nth_element(v, n, n / 2).
 *
 * **Precondition: k < n**, asserted in debug builds and undefined
 * otherwise; an empty array has no element at any position.
 *
 * Introselect: quickselect with a median-of-three pivot, partitioned
 * three ways so that a run of equal values is settled in one pass rather
 * than split again and again, and falling back to sorting the remaining
 * range with morfo_sort once the loop passes 2·log₂ n levels. O(n)
 * comparisons on average, O(n log n) in the worst case, no allocation.
 * Not stable, as no host's nth_element is.
 *
 * Comparison is C's own < and >. Where a NaN takes part the order is
 * unspecified (only morfo_sort places one), but every loop is bounded by
 * index and not by a sentinel comparison, so a NaN never reads outside
 * the array.
 *
 * Prefer the morfo_nth_element(v, n, k) macro below over calling these
 * directly.
 */
int morfo_nth_element_int(int *v, size_t n, size_t k);
long morfo_nth_element_long(long *v, size_t n, size_t k);
long long morfo_nth_element_longlong(long long *v, size_t n, size_t k);
double morfo_nth_element_double(double *v, size_t n, size_t k);
float morfo_nth_element_float(float *v, size_t n, size_t k);

/*
 * Dispatches on the pointer type of `v`, which carries the element type
 * and with it the type returned. No const arms — the selection writes to
 * `v`, as morfo_sort does:
 *
 *   size_t n;
 *   int *arr = morfo_readln(int, &n);
 *   int median = morfo_nth_element(arr, n, n / 2);
 */
#define morfo_nth_element(v, n, k) \
    (_Generic((v), \
        int *: morfo_nth_element_int, \
        long *: morfo_nth_element_long, \
        long long *: morfo_nth_element_longlong, \
        double *: morfo_nth_element_double, \
        float *: morfo_nth_element_float \
    )((v), (n), (k)))

#endif
