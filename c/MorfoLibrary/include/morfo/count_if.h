#ifndef MORFO_COUNT_IF_H
#define MORFO_COUNT_IF_H

#include <stddef.h>

/*
 * Counts how many of the first `n` values in `v` satisfy `pred` — the
 * predicate counterpart to morfo_count. An empty array (n == 0) counts
 * to 0; `v` is never written to.
 *
 * Prefer the morfo_count_if(v, n, pred) macro below over calling these
 * directly.
 */
size_t morfo_count_if_int(const int *v, size_t n, bool (*pred)(int));
size_t morfo_count_if_long(const long *v, size_t n, bool (*pred)(long));
size_t morfo_count_if_longlong(const long long *v, size_t n, bool (*pred)(long long));
size_t morfo_count_if_double(const double *v, size_t n, bool (*pred)(double));
size_t morfo_count_if_float(const float *v, size_t n, bool (*pred)(float));
size_t morfo_count_if_char(const char *v, size_t n, bool (*pred)(char));

/*
 * Dispatches on the pointer type of `v`, which carries the element type:
 *
 *   static bool on_time(int t) { return t <= 0; }
 *   ...
 *   size_t n;
 *   int *arrival_times = morfo_readln(int, &n);
 *   size_t on_time_count = morfo_count_if(arrival_times, n, on_time);
 *
 * Every type is listed twice, once as `T *` and once as `const T *`, so
 * that counting over a const array compiles.
 */
#define morfo_count_if(v, n, pred) \
    (_Generic((v), \
        int *: morfo_count_if_int, \
        const int *: morfo_count_if_int, \
        long *: morfo_count_if_long, \
        const long *: morfo_count_if_long, \
        long long *: morfo_count_if_longlong, \
        const long long *: morfo_count_if_longlong, \
        double *: morfo_count_if_double, \
        const double *: morfo_count_if_double, \
        float *: morfo_count_if_float, \
        const float *: morfo_count_if_float, \
        char *: morfo_count_if_char, \
        const char *: morfo_count_if_char \
    )((v), (n), (pred)))

#endif
