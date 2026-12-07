#ifndef MORFO_PRINT_H
#define MORFO_PRINT_H

#include <stddef.h>

/*
 * Prints the n elements of v on one line, joined by sep, followed by a
 * newline. Prefer the morfo_print_sep(v, n, sep) macro below over calling
 * these directly. The numeric set matches morfo_read_n's: int, long,
 * long long, double, float; char * covers an array of C strings, and
 * const char * one of strings that are not to be written, which is what an
 * array of literals is: C converts a char ** to a char *const * and to
 * nothing with a const further in, so the two have a function each.
 *
 * A double or a float is written as the shortest decimal text that reads
 * back as the same value, with no exponent: 0.1, 1234567, 0.0000001. For
 * a fixed number of places, printf is the tool.
 */
void morfo_print_sep_int(const int *v, size_t n, const char *sep);
void morfo_print_sep_long(const long *v, size_t n, const char *sep);
void morfo_print_sep_longlong(const long long *v, size_t n, const char *sep);
void morfo_print_sep_double(const double *v, size_t n, const char *sep);
void morfo_print_sep_float(const float *v, size_t n, const char *sep);
void morfo_print_sep_string(char *const *v, size_t n, const char *sep);
void morfo_print_sep_const_string(const char *const *v, size_t n, const char *sep);

/*
 * Prints each of the n elements of v on its own line. Prefer the
 * morfo_println(v, n) macro below over calling these directly.
 */
void morfo_println_int(const int *v, size_t n);
void morfo_println_long(const long *v, size_t n);
void morfo_println_longlong(const long long *v, size_t n);
void morfo_println_double(const double *v, size_t n);
void morfo_println_float(const float *v, size_t n);
void morfo_println_string(char *const *v, size_t n);
void morfo_println_const_string(const char *const *v, size_t n);

/*
 * Prints the n elements of v on one line, space-separated. Dispatches on
 * the pointer type of v.
 *
 *   int vec[5] = {1, 2, 3, 4, 5};
 *   morfo_print(vec, 5);
 */
#define morfo_print(v, n) morfo_print_sep((v), (n), " ")

/*
 * Same as morfo_print, but with an explicit separator instead of a space.
 *
 *   morfo_print_sep(vec, 5, ", ");
 */
#define morfo_print_sep(v, n, sep) \
    (_Generic((v), \
        int *: morfo_print_sep_int, \
        const int *: morfo_print_sep_int, \
        long *: morfo_print_sep_long, \
        const long *: morfo_print_sep_long, \
        long long *: morfo_print_sep_longlong, \
        const long long *: morfo_print_sep_longlong, \
        double *: morfo_print_sep_double, \
        const double *: morfo_print_sep_double, \
        float *: morfo_print_sep_float, \
        const float *: morfo_print_sep_float, \
        char **: morfo_print_sep_string, \
        char *const *: morfo_print_sep_string, \
        const char **: morfo_print_sep_const_string, \
        const char *const *: morfo_print_sep_const_string \
    )((v), (n), (sep)))

/*
 * Prints each of the n elements of v on its own line. Dispatches on the
 * pointer type of v.
 *
 *   morfo_println(vec, 5);
 */
#define morfo_println(v, n) \
    (_Generic((v), \
        int *: morfo_println_int, \
        const int *: morfo_println_int, \
        long *: morfo_println_long, \
        const long *: morfo_println_long, \
        long long *: morfo_println_longlong, \
        const long long *: morfo_println_longlong, \
        double *: morfo_println_double, \
        const double *: morfo_println_double, \
        float *: morfo_println_float, \
        const float *: morfo_println_float, \
        char **: morfo_println_string, \
        char *const *: morfo_println_string, \
        const char **: morfo_println_const_string, \
        const char *const *: morfo_println_const_string \
    )((v), (n)))

#endif
