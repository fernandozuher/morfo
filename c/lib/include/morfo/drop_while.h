#ifndef MORFO_DROP_WHILE_H
#define MORFO_DROP_WHILE_H

#include <stddef.h>

/*
 * The index at which the rest of `v` begins once the leading run
 * satisfying `pred` has been dropped: the rest is v + result, of length
 * n - result. `v` is never written to and nothing is copied.
 *
 * `pred` is called once per element up to and including the first
 * failure, and never after it; an empty array drops nothing. Together
 * with morfo_take_while this covers the array — the taken prefix and the
 * dropped-past suffix are the same cut, which is why the two functions
 * return the same number under different names. Which one to call is a
 * matter of what the call site is about to do with it.
 *
 * O(k) calls for a run of k, no allocation.
 *
 * Prefer the morfo_drop_while(v, n, pred) macro below over calling these
 * directly.
 */
size_t morfo_drop_while_int(const int *v, size_t n, bool (*pred)(int));
size_t morfo_drop_while_long(const long *v, size_t n, bool (*pred)(long));
size_t morfo_drop_while_longlong(const long long *v, size_t n, bool (*pred)(long long));
size_t morfo_drop_while_double(const double *v, size_t n, bool (*pred)(double));
size_t morfo_drop_while_float(const float *v, size_t n, bool (*pred)(float));
size_t morfo_drop_while_char(const char *v, size_t n, bool (*pred)(char));

/*
 * Dispatches on the pointer type of `v`, which carries the element type:
 *
 *   static bool blank(char c) { return c == ' '; }
 *   ...
 *   char *line = morfo_read(char *);
 *   size_t start = morfo_drop_while(line, strlen(line), blank);
 *   puts(line + start);
 *
 * Every type is listed twice, once as `T *` and once as `const T *`, so
 * that scanning a const array compiles.
 */
#define morfo_drop_while(v, n, pred) \
    (_Generic((v), \
        int *: morfo_drop_while_int, \
        const int *: morfo_drop_while_int, \
        long *: morfo_drop_while_long, \
        const long *: morfo_drop_while_long, \
        long long *: morfo_drop_while_longlong, \
        const long long *: morfo_drop_while_longlong, \
        double *: morfo_drop_while_double, \
        const double *: morfo_drop_while_double, \
        float *: morfo_drop_while_float, \
        const float *: morfo_drop_while_float, \
        char *: morfo_drop_while_char, \
        const char *: morfo_drop_while_char \
    )((v), (n), (pred)))

#endif
