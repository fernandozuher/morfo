#ifndef MORFO_UNIQUE_H
#define MORFO_UNIQUE_H

#include <stddef.h>

/*
 * Removes adjacent duplicates from the first `n` values of `v` in place
 * and returns the new length; the values past it are unspecified, like
 * std::unique's. Adjacent, not global: on sorted input that is full
 * deduplication — morfo_sort first if the array isn't sorted yet.
 *
 * Prefer the morfo_unique(v, n) macro below over calling these directly.
 */
[[nodiscard]] size_t morfo_unique_int(int *v, size_t n);
[[nodiscard]] size_t morfo_unique_long(long *v, size_t n);
[[nodiscard]] size_t morfo_unique_longlong(long long *v, size_t n);
[[nodiscard]] size_t morfo_unique_double(double *v, size_t n);
[[nodiscard]] size_t morfo_unique_float(float *v, size_t n);

/*
 * Dispatches on the pointer type of `v`, which carries the element type.
 * No const arms — deduplication writes to `v`, same as morfo_sort.
 *
 *   size_t n;
 *   int *ranked = morfo_readln(int, &n);
 *   morfo_sort(ranked, n);
 *   size_t distinct = morfo_unique(ranked, n);
 */
#define morfo_unique(v, n) \
    (_Generic((v), \
        int *: morfo_unique_int, \
        long *: morfo_unique_long, \
        long long *: morfo_unique_longlong, \
        double *: morfo_unique_double, \
        float *: morfo_unique_float \
    )((v), (n)))

#endif
