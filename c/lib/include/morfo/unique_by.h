#ifndef MORFO_UNIQUE_BY_H
#define MORFO_UNIQUE_BY_H

#include <stddef.h>

/*
 * morfo_unique with a key: removes adjacent values of `v` whose `key` is
 * equal to the one before, in place, and returns the new length. The
 * first of each adjacent run survives, and the values past the returned
 * length are unspecified, exactly as morfo_unique leaves them.
 *
 * Adjacent, not distinct. On input sorted by that key it is a full
 * deduplication — morfo_sort first, or sort by the key yourself, if the
 * array is not in key order yet. This is deliberately *not*
 * distinct-by-key over unsorted input, which is a different operation
 * whose cost is a hash table.
 *
 * `key` maps an element to an element of the same type, C having no
 * closures and no second type parameter to build a key from: a key of
 * `x % 10` or of `fabs(x)` is what the shape is for. It is called once
 * per element — the running survivor keeps its key — for O(n) calls and
 * O(1) space.
 *
 * Prefer the morfo_unique_by(v, n, key) macro below over calling these
 * directly.
 */
[[nodiscard]] size_t morfo_unique_by_int(int *v, size_t n, int (*key)(int));
[[nodiscard]] size_t morfo_unique_by_long(long *v, size_t n, long (*key)(long));
[[nodiscard]] size_t morfo_unique_by_longlong(long long *v, size_t n, long long (*key)(long long));
[[nodiscard]] size_t morfo_unique_by_double(double *v, size_t n, double (*key)(double));
[[nodiscard]] size_t morfo_unique_by_float(float *v, size_t n, float (*key)(float));
[[nodiscard]] size_t morfo_unique_by_char(char *v, size_t n, char (*key)(char));

/*
 * Dispatches on the pointer type of `v`, which carries the element type.
 * No const arms — deduplication writes to `v`, same as morfo_unique.
 *
 *   static int decade(int x) { return x / 10; }
 *   ...
 *   size_t n;
 *   int *arr = morfo_readln(int, &n);
 *   morfo_sort(arr, n);
 *   size_t decades = morfo_unique_by(arr, n, decade);
 */
#define morfo_unique_by(v, n, key) \
    (_Generic((v), \
        int *: morfo_unique_by_int, \
        long *: morfo_unique_by_long, \
        long long *: morfo_unique_by_longlong, \
        double *: morfo_unique_by_double, \
        float *: morfo_unique_by_float, \
        char *: morfo_unique_by_char \
    )((v), (n), (key)))

#endif
