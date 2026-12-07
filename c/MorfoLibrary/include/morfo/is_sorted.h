#ifndef MORFO_IS_SORTED_H
#define MORFO_IS_SORTED_H

#include <stddef.h>

/*
 * Whether the first `n` values of `v` are in ascending order, comparing
 * each element with the one before it. Non-strict, so equal neighbours
 * are sorted; an empty array and a single element are sorted. Returns at
 * the first pair out of order, and `v` is never written to.
 *
 * The test is !(v[i - 1] <= v[i]) rather than v[i] < v[i - 1], which
 * matters only for the float arms and is the answer C itself gives
 * there: every comparison against a NaN is false, so a NaN neighbour is
 * not in order and an array holding one is not sorted.
 *
 * O(n) comparisons, no allocation. What this has over the hand-written
 * loop is the boundary — `n - 1` is size_t arithmetic, so the obvious
 * `for (i = 0; i < n - 1; i++)` walks the whole address space on an
 * empty array.
 *
 * Prefer the morfo_is_sorted(v, n) macro below over calling these
 * directly.
 */
bool morfo_is_sorted_int(const int *v, size_t n);
bool morfo_is_sorted_long(const long *v, size_t n);
bool morfo_is_sorted_longlong(const long long *v, size_t n);
bool morfo_is_sorted_double(const double *v, size_t n);
bool morfo_is_sorted_float(const float *v, size_t n);
bool morfo_is_sorted_char(const char *v, size_t n);

/*
 * Dispatches on the pointer type of `v`, which carries the element type:
 *
 *   size_t n;
 *   int *arr = morfo_readln(int, &n);
 *   if (!morfo_is_sorted(arr, n)) {
 *       morfo_sort(arr, n);
 *   }
 *
 * Every type is listed twice, once as `T *` and once as `const T *`, so
 * that testing a const array compiles.
 */
#define morfo_is_sorted(v, n) \
    (_Generic((v), \
        int *: morfo_is_sorted_int, \
        const int *: morfo_is_sorted_int, \
        long *: morfo_is_sorted_long, \
        const long *: morfo_is_sorted_long, \
        long long *: morfo_is_sorted_longlong, \
        const long long *: morfo_is_sorted_longlong, \
        double *: morfo_is_sorted_double, \
        const double *: morfo_is_sorted_double, \
        float *: morfo_is_sorted_float, \
        const float *: morfo_is_sorted_float, \
        char *: morfo_is_sorted_char, \
        const char *: morfo_is_sorted_char \
    )((v), (n)))

/*
 * Whether the first `n` values of `v` are in the order a sort **by
 * `cmp`** would leave them: each neighbouring pair must have
 * `cmp(previous, next)` not positive. `cmp` is the comparator
 * morfo_max_by takes — qsort's convention on two values, negative when
 * the first comes first, 0 on a tie, positive when the second does — so
 * equal neighbours are in order, and an empty array and a single element
 * are sorted. Returns at the first pair out of order, after n - 1 calls
 * at most, and `v` is never written to.
 *
 * The comparator is the whole of the ordering: a NaN is in order exactly
 * where `cmp` says it is. O(n) calls, no allocation.
 *
 * Prefer the morfo_is_sorted_by(v, n, cmp) macro below over calling
 * these directly.
 */
bool morfo_is_sorted_by_int(const int *v, size_t n, int (*cmp)(int, int));
bool morfo_is_sorted_by_long(const long *v, size_t n, int (*cmp)(long, long));
bool morfo_is_sorted_by_longlong(const long long *v, size_t n,
                                 int (*cmp)(long long, long long));
bool morfo_is_sorted_by_double(const double *v, size_t n, int (*cmp)(double, double));
bool morfo_is_sorted_by_float(const float *v, size_t n, int (*cmp)(float, float));
bool morfo_is_sorted_by_char(const char *v, size_t n, int (*cmp)(char, char));

/*
 * Dispatches on the pointer type of `v`, which carries the element type;
 * `cmp` takes two of it:
 *
 *   static int descending(int a, int b) { return (a < b) - (a > b); }
 *   ...
 *   int arr[] = {3, 2, 1};
 *   bool ok = morfo_is_sorted_by(arr, 3, descending);
 *
 * Every type is listed twice, once as `T *` and once as `const T *`, so
 * that testing a const array compiles.
 */
#define morfo_is_sorted_by(v, n, cmp) \
    (_Generic((v), \
        int *: morfo_is_sorted_by_int, \
        const int *: morfo_is_sorted_by_int, \
        long *: morfo_is_sorted_by_long, \
        const long *: morfo_is_sorted_by_long, \
        long long *: morfo_is_sorted_by_longlong, \
        const long long *: morfo_is_sorted_by_longlong, \
        double *: morfo_is_sorted_by_double, \
        const double *: morfo_is_sorted_by_double, \
        float *: morfo_is_sorted_by_float, \
        const float *: morfo_is_sorted_by_float, \
        char *: morfo_is_sorted_by_char, \
        const char *: morfo_is_sorted_by_char \
    )((v), (n), (cmp)))

#endif
