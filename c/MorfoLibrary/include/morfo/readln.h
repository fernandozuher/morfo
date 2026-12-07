#ifndef MORFO_READLN_H
#define MORFO_READLN_H

#include <stddef.h>

/*
 * Reads a full line, splits it on whitespace, parses every token as the
 * given scalar type, and returns a heap-allocated array of exactly that
 * many elements, writing the element count to *out_len (a C array doesn't
 * carry its own length). Prefer the morfo_readln(T, out_len) macro below
 * over calling these directly. Caller must free() the returned pointer.
 */
[[nodiscard]] int *morfo_readln_int(size_t *out_len);
[[nodiscard]] long *morfo_readln_long(size_t *out_len);
[[nodiscard]] long long *morfo_readln_longlong(size_t *out_len);
[[nodiscard]] double *morfo_readln_double(size_t *out_len);
[[nodiscard]] float *morfo_readln_float(size_t *out_len);

/*
 * The same line as its words: an array of *out_len strings, each
 * heap-allocated on its own, as morfo_read(char *) hands one out. Caller
 * must free() each string and then the array.
 */
[[nodiscard]] char **morfo_readln_string(size_t *out_len);

/*
 * Keyed on the type name T, there being no caller-owned buffer to
 * dispatch on:
 *
 *   size_t n;
 *   int *vec = morfo_readln(int, &n);
 *   for (size_t i = 0; i < n; i++) { ... vec[i] ... }
 *   free(vec);
 *
 *   char **words = morfo_readln(char *, &n);
 *   for (size_t i = 0; i < n; i++) { ... words[i] ...; free(words[i]); }
 *   free(words);
 */
#define morfo_readln(T, out_len) \
    (_Generic((T){0}, \
        int: morfo_readln_int, \
        long: morfo_readln_long, \
        long long: morfo_readln_longlong, \
        double: morfo_readln_double, \
        float: morfo_readln_float, \
        char *: morfo_readln_string \
    )(out_len))

#endif
