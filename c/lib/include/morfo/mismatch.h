#ifndef MORFO_MISMATCH_H
#define MORFO_MISMATCH_H

#include <stddef.h>

/*
 * The first index at which the first `n` values of `a` and the first `m`
 * of `b` differ — equivalently, the length of their common prefix. When
 * one is a prefix of the other the answer is the shorter length, so the
 * result is always an index into both, in [0, min(n, m)]. Two equal
 * sequences give their common length, and an empty one gives 0. Neither
 * array is written to.
 *
 * The reading is total on purpose: there is no absent answer and no
 * negative one. Java's Arrays.mismatch reports -1 for equal inputs,
 * which forces a branch at every call site; the common-prefix length is
 * the same fact without it.
 *
 * O(min(n, m)) comparisons, no allocation. Comparison is C's own ==, so
 * the float arms carry its semantics: two NaNs at the same position
 * compare unequal, and the mismatch is reported there.
 *
 * Prefer the morfo_mismatch(a, n, b, m) macro below over calling these
 * directly.
 */
size_t morfo_mismatch_int(const int *a, size_t n, const int *b, size_t m);
size_t morfo_mismatch_long(const long *a, size_t n, const long *b, size_t m);
size_t morfo_mismatch_longlong(const long long *a, size_t n, const long long *b, size_t m);
size_t morfo_mismatch_double(const double *a, size_t n, const double *b, size_t m);
size_t morfo_mismatch_float(const float *a, size_t n, const float *b, size_t m);
size_t morfo_mismatch_char(const char *a, size_t n, const char *b, size_t m);

/*
 * Dispatches on the pointer type of `a`, which carries the element type;
 * `b` has to hold the same type:
 *
 *   size_t n, m;
 *   int *before = morfo_readln(int, &n);
 *   int *after = morfo_readln(int, &m);
 *   size_t unchanged = morfo_mismatch(before, n, after, m);
 *
 * Every type is listed twice, once as `T *` and once as `const T *`, so
 * that comparing const arrays compiles.
 */
#define morfo_mismatch(a, n, b, m) \
    (_Generic((a), \
        int *: morfo_mismatch_int, \
        const int *: morfo_mismatch_int, \
        long *: morfo_mismatch_long, \
        const long *: morfo_mismatch_long, \
        long long *: morfo_mismatch_longlong, \
        const long long *: morfo_mismatch_longlong, \
        double *: morfo_mismatch_double, \
        const double *: morfo_mismatch_double, \
        float *: morfo_mismatch_float, \
        const float *: morfo_mismatch_float, \
        char *: morfo_mismatch_char, \
        const char *: morfo_mismatch_char \
    )((a), (n), (b), (m)))

#endif
