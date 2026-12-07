#ifndef MORFO_BINARY_SEARCH_H
#define MORFO_BINARY_SEARCH_H

#include <stddef.h>

/*
 * Whether `x` is among the first `n` values of `v`, which must be sorted
 * ascending: a bool, not a position. It is morfo_lower_bound followed by
 * one equality test — `<` to find the first element not before `x`, then
 * `==` on the element found there — under the name the question has.
 * An empty array gives false, and `v` is never written to.
 *
 * Sorted ascending is a precondition, not a check, as for
 * morfo_lower_bound: an unsorted array gives an unspecified answer
 * rather than a crash. Comparison is C's own, so the float arms never
 * find a NaN, itself included. O(log n) comparisons, no allocation.
 *
 * What this has over bsearch is the call: bsearch wants a comparator
 * function per type and the key passed by address, and answers with a
 * pointer the caller then tests against NULL.
 *
 * Prefer the morfo_binary_search(v, n, x) macro below over calling these
 * directly.
 */
bool morfo_binary_search_int(const int *v, size_t n, int x);
bool morfo_binary_search_long(const long *v, size_t n, long x);
bool morfo_binary_search_longlong(const long long *v, size_t n, long long x);
bool morfo_binary_search_double(const double *v, size_t n, double x);
bool morfo_binary_search_float(const float *v, size_t n, float x);
bool morfo_binary_search_char(const char *v, size_t n, char x);

/*
 * Dispatches on the pointer type of `v`, which carries the element type:
 *
 *   size_t n;
 *   int *arr = morfo_readln(int, &n);
 *   morfo_sort(arr, n);
 *   if (morfo_binary_search(arr, n, 10)) {
 *       puts("ten is there");
 *   }
 *
 * Every type is listed twice, once as `T *` and once as `const T *`, so
 * that searching a const array compiles.
 */
#define morfo_binary_search(v, n, x) \
    (_Generic((v), \
        int *: morfo_binary_search_int, \
        const int *: morfo_binary_search_int, \
        long *: morfo_binary_search_long, \
        const long *: morfo_binary_search_long, \
        long long *: morfo_binary_search_longlong, \
        const long long *: morfo_binary_search_longlong, \
        double *: morfo_binary_search_double, \
        const double *: morfo_binary_search_double, \
        float *: morfo_binary_search_float, \
        const float *: morfo_binary_search_float, \
        char *: morfo_binary_search_char, \
        const char *: morfo_binary_search_char \
    )((v), (n), (x)))

#endif
