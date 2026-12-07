#ifndef MORFO_READ_H
#define MORFO_READ_H

#include <stddef.h>

/*
 * Reads a single whitespace-delimited token as the given scalar type.
 * Prefer the morfo_read(T) macro below over calling these directly.
 * Both `long` and `long long` are supported as distinct types — unlike
 * `long long`, `long`'s width isn't fixed by the standard (32 bits on
 * Windows, 64 on Linux/macOS), so pick `long` only when that native,
 * platform-dependent width is actually what's needed (e.g. interop with
 * a `long`-typed C API); `long long` is the portable "big integer" type.
 */
int morfo_read_int(void);
long morfo_read_long(void);
long long morfo_read_longlong(void);
double morfo_read_double(void);
float morfo_read_float(void);
[[nodiscard]] char *morfo_read_string(void); /* caller must free() the result */

/*
 * Reads exactly `n` whitespace-delimited tokens (may span lines) into the
 * caller-owned array `out`. Prefer the morfo_read_n(out, n) macro below.
 */
void morfo_read_n_int(int *out, size_t n);
void morfo_read_n_long(long *out, size_t n);
void morfo_read_n_longlong(long long *out, size_t n);
void morfo_read_n_double(double *out, size_t n);
void morfo_read_n_float(float *out, size_t n);

/*
 * Same as morfo_read_n_*, but heap-allocates the array itself instead of
 * requiring a caller-owned buffer — useful since `n` is typically only
 * known at runtime (read from input), and an array of a length read from
 * input does not belong on the stack. Prefer the
 * morfo_read_n_alloc(T, n) macro below. Caller must free() the result.
 */
[[nodiscard]] int *morfo_read_n_alloc_int(size_t n);
[[nodiscard]] long *morfo_read_n_alloc_long(size_t n);
[[nodiscard]] long long *morfo_read_n_alloc_longlong(size_t n);
[[nodiscard]] double *morfo_read_n_alloc_double(size_t n);
[[nodiscard]] float *morfo_read_n_alloc_float(size_t n);

/*
 * Reads a single whitespace-delimited token as type T, named explicitly:
 *
 *   int n = morfo_read(int);
 *   double x = morfo_read(double);
 *   char *s = morfo_read(char *); // caller must free(s)
 */
#define morfo_read(T) \
    (_Generic((T){0}, \
        int: morfo_read_int, \
        long: morfo_read_long, \
        long long: morfo_read_longlong, \
        double: morfo_read_double, \
        float: morfo_read_float, \
        char *: morfo_read_string \
    )())

/*
 * Reads `n` whitespace-delimited tokens into the caller-owned array `out`
 * (may span lines). Dispatches on the pointer type of `out`.
 *
 *   int vec[5];
 *   morfo_read_n(vec, 5);
 */
#define morfo_read_n(out, n) \
    (_Generic((out), \
        int *: morfo_read_n_int, \
        long *: morfo_read_n_long, \
        long long *: morfo_read_n_longlong, \
        double *: morfo_read_n_double, \
        float *: morfo_read_n_float \
    )((out), (n)))

/*
 * Keyed on the type name T, there being no caller-owned buffer to
 * dispatch on:
 *
 *   int *vec = morfo_read_n_alloc(int, n);
 *   // ... vec[0..n) ...
 *   free(vec);
 */
#define morfo_read_n_alloc(T, n) \
    (_Generic((T){0}, \
        int: morfo_read_n_alloc_int, \
        long: morfo_read_n_alloc_long, \
        long long: morfo_read_n_alloc_longlong, \
        double: morfo_read_n_alloc_double, \
        float: morfo_read_n_alloc_float \
    )(n))

/*
 * One read per destination, through pointers to the variables:
 *
 *   int x1, v1, x2, v2;
 *   morfo_read_many(&x1, &v1, &x2, &v2);
 *
 * The morfo spelling of one scanf line — each argument dispatches on its
 * own pointer type, so the destinations may mix types freely, `char **`
 * included (the read string is heap-allocated; caller must free() it,
 * same as morfo_read(char *)). Takes 2 to 8 destinations; the reads are
 * comma-sequenced, so they happen strictly left to right.
 */
#define MORFO_READ_INTO_(p) \
    (*(p) = _Generic((p), \
        int *: morfo_read_int, \
        long *: morfo_read_long, \
        long long *: morfo_read_longlong, \
        double *: morfo_read_double, \
        float *: morfo_read_float, \
        char **: morfo_read_string \
    )())

#define MORFO_READ_MANY_2_(a, b) (MORFO_READ_INTO_(a), MORFO_READ_INTO_(b))
#define MORFO_READ_MANY_3_(a, ...) (MORFO_READ_INTO_(a), MORFO_READ_MANY_2_(__VA_ARGS__))
#define MORFO_READ_MANY_4_(a, ...) (MORFO_READ_INTO_(a), MORFO_READ_MANY_3_(__VA_ARGS__))
#define MORFO_READ_MANY_5_(a, ...) (MORFO_READ_INTO_(a), MORFO_READ_MANY_4_(__VA_ARGS__))
#define MORFO_READ_MANY_6_(a, ...) (MORFO_READ_INTO_(a), MORFO_READ_MANY_5_(__VA_ARGS__))
#define MORFO_READ_MANY_7_(a, ...) (MORFO_READ_INTO_(a), MORFO_READ_MANY_6_(__VA_ARGS__))
#define MORFO_READ_MANY_8_(a, ...) (MORFO_READ_INTO_(a), MORFO_READ_MANY_7_(__VA_ARGS__))

#define MORFO_READ_MANY_PICK_(_1, _2, _3, _4, _5, _6, _7, _8, name, ...) name

#define morfo_read_many(...) \
    MORFO_READ_MANY_PICK_(__VA_ARGS__, \
        MORFO_READ_MANY_8_, MORFO_READ_MANY_7_, MORFO_READ_MANY_6_, \
        MORFO_READ_MANY_5_, MORFO_READ_MANY_4_, MORFO_READ_MANY_3_, \
        MORFO_READ_MANY_2_, MORFO_READ_MANY_1_IS_JUST_MORFO_READ_)(__VA_ARGS__)

#endif
