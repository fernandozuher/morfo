#ifndef MORFO_TAKE_WHILE_H
#define MORFO_TAKE_WHILE_H

#include <stddef.h>

/*
 * The length of the longest leading run of the first `n` values of `v`
 * satisfying `pred` — that is, the number of elements taken. `v` itself
 * is never written to and nothing is copied: the run is v[0 .. result),
 * which the caller passes on as a pointer and a length like any other
 * array in this port.
 *
 * `pred` is called once per element up to and including the first
 * failure, and never after it; an empty array takes nothing. The number
 * this returns is the one morfo_drop_while returns, which is why the two
 * are separate names for one answer — where the run ends is where the
 * rest begins, and the call site reads differently at each.
 *
 * O(k) calls for a run of k, no allocation.
 *
 * Prefer the morfo_take_while(v, n, pred) macro below over calling these
 * directly.
 */
size_t morfo_take_while_int(const int *v, size_t n, bool (*pred)(int));
size_t morfo_take_while_long(const long *v, size_t n, bool (*pred)(long));
size_t morfo_take_while_longlong(const long long *v, size_t n, bool (*pred)(long long));
size_t morfo_take_while_double(const double *v, size_t n, bool (*pred)(double));
size_t morfo_take_while_float(const float *v, size_t n, bool (*pred)(float));
size_t morfo_take_while_char(const char *v, size_t n, bool (*pred)(char));

/*
 * Dispatches on the pointer type of `v`, which carries the element type:
 *
 *   static bool positive(int x) { return x > 0; }
 *   ...
 *   size_t n;
 *   int *arr = morfo_readln(int, &n);
 *   size_t leading = morfo_take_while(arr, n, positive);
 *   morfo_println(arr, leading);
 *
 * Every type is listed twice, once as `T *` and once as `const T *`, so
 * that scanning a const array compiles.
 */
#define morfo_take_while(v, n, pred) \
    (_Generic((v), \
        int *: morfo_take_while_int, \
        const int *: morfo_take_while_int, \
        long *: morfo_take_while_long, \
        const long *: morfo_take_while_long, \
        long long *: morfo_take_while_longlong, \
        const long long *: morfo_take_while_longlong, \
        double *: morfo_take_while_double, \
        const double *: morfo_take_while_double, \
        float *: morfo_take_while_float, \
        const float *: morfo_take_while_float, \
        char *: morfo_take_while_char, \
        const char *: morfo_take_while_char \
    )((v), (n), (pred)))

#endif
