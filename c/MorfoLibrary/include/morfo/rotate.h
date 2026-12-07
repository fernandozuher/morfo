#ifndef MORFO_ROTATE_H
#define MORFO_ROTATE_H

#include <stddef.h>

/*
 * Moves the first `k` of the first `n` values of `v` to the back, in
 * place: morfo_rotate(arr, 4, 1) turns 1 2 3 4 into 2 3 4 1. A positive
 * `k` rotates left, matching Rust's rotate_left and Ruby's rotate; a
 * negative `k` rotates right by -k, which is why `k` is signed.
 *
 * `k` is reduced modulo `n`, negatives included, so any value is legal
 * and none is an error. An empty array and a single element are left
 * alone.
 *
 * The three-reversal rotation: reverse the front, reverse the back,
 * reverse the whole. O(n) moves and O(1) space — no copy of the array is
 * made, which is what this has over the slice-and-concatenate fold.
 *
 * Prefer the morfo_rotate(v, n, k) macro below over calling these
 * directly.
 */
void morfo_rotate_int(int *v, size_t n, ptrdiff_t k);
void morfo_rotate_long(long *v, size_t n, ptrdiff_t k);
void morfo_rotate_longlong(long long *v, size_t n, ptrdiff_t k);
void morfo_rotate_double(double *v, size_t n, ptrdiff_t k);
void morfo_rotate_float(float *v, size_t n, ptrdiff_t k);
void morfo_rotate_char(char *v, size_t n, ptrdiff_t k);

/*
 * Dispatches on the pointer type of `v`, which carries the element type.
 * No const arms — rotating writes to `v`, same as morfo_sort.
 *
 *   size_t n;
 *   int *arr = morfo_readln(int, &n);
 *   morfo_rotate(arr, n, -1);   // the last element becomes the first
 */
#define morfo_rotate(v, n, k) \
    (_Generic((v), \
        int *: morfo_rotate_int, \
        long *: morfo_rotate_long, \
        long long *: morfo_rotate_longlong, \
        double *: morfo_rotate_double, \
        float *: morfo_rotate_float, \
        char *: morfo_rotate_char \
    )((v), (n), (k)))

#endif
