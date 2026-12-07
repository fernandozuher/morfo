#ifndef MORFO_COUNT_H
#define MORFO_COUNT_H

#include <stddef.h>

/*
 * Counts how many of the first `n` values in `v` equal `target`. An empty
 * array (n == 0) counts to 0; `v` is never written to.
 *
 * Comparison is C's own ==, so the float forms carry its float
 * semantics: a NaN target counts 0 no matter how many NaNs the array
 * holds, NaN comparing equal to nothing, itself included.
 *
 * Prefer the morfo_count(v, n, target) macro below over calling these
 * directly.
 */
size_t morfo_count_int(const int *v, size_t n, int target);
size_t morfo_count_long(const long *v, size_t n, long target);
size_t morfo_count_longlong(const long long *v, size_t n, long long target);
size_t morfo_count_double(const double *v, size_t n, double target);
size_t morfo_count_float(const float *v, size_t n, float target);
size_t morfo_count_char(const char *v, size_t n, char target);

/*
 * Dispatches on the pointer type of `v`, which carries the element type:
 *
 *   size_t n;
 *   int *candles = morfo_readln(int, &n);
 *   size_t tallest = morfo_count(candles, n, 4);
 *
 * Every type is listed twice, once as `T *` and once as `const T *`, so
 * that counting over a const array compiles.
 *
 * The char arms serve the strings morfo_read(char *) produces — pass
 * strlen(s) as `n`:
 *
 *   char *str = morfo_read(char *);
 *   size_t as = morfo_count(str, strlen(str), 'a');
 */
#define morfo_count(v, n, target) \
    (_Generic((v), \
        int *: morfo_count_int, \
        const int *: morfo_count_int, \
        long *: morfo_count_long, \
        const long *: morfo_count_long, \
        long long *: morfo_count_longlong, \
        const long long *: morfo_count_longlong, \
        double *: morfo_count_double, \
        const double *: morfo_count_double, \
        float *: morfo_count_float, \
        const float *: morfo_count_float, \
        char *: morfo_count_char, \
        const char *: morfo_count_char \
    )((v), (n), (target)))

#endif
