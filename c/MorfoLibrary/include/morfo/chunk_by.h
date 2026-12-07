#ifndef MORFO_CHUNK_BY_H
#define MORFO_CHUNK_BY_H

#include <stddef.h>

/*
 * Cuts the first `n` values of `v` into its **runs** — consecutive
 * elements stay together while `same(previous, next)` holds for each
 * neighbouring pair — and returns how many runs there are, writing the
 * index each one starts at into `starts`. {1, 1, 2, 3, 3} with equality
 * gives 3 and starts {0, 2, 3}. Run r is v[starts[r] .. starts[r + 1]),
 * the last one ending at `n`; the caller passes each on as a pointer and
 * a length like any other array in this port.
 *
 * `starts` is the caller's buffer, of room for `n` — every element its
 * own run is the most there can be — so this allocates nothing, and `v`
 * is neither copied nor written to. An empty array has no runs: 0, and
 * `starts` is not touched. Otherwise starts[0] is always 0.
 *
 * `same` is **binary**, called on two neighbours, as Rust's and C++'s
 * chunk_by take it: n - 1 calls, once per neighbouring pair, in order. A
 * key is the common case and is one line, `key(a) == key(b)`. O(n).
 *
 * What this has over the loop it replaces is the last run: the
 * hand-written version opens a run on each change and forgets to close
 * the final one, which nothing in the loop body ever reaches.
 *
 * Prefer the morfo_chunk_by(v, n, same, starts) macro below over calling
 * these directly.
 */
size_t morfo_chunk_by_int(const int *v, size_t n, bool (*same)(int, int), size_t *starts);
size_t morfo_chunk_by_long(const long *v, size_t n, bool (*same)(long, long), size_t *starts);
size_t morfo_chunk_by_longlong(const long long *v, size_t n, bool (*same)(long long, long long),
                               size_t *starts);
size_t morfo_chunk_by_double(const double *v, size_t n, bool (*same)(double, double),
                             size_t *starts);
size_t morfo_chunk_by_float(const float *v, size_t n, bool (*same)(float, float),
                            size_t *starts);
size_t morfo_chunk_by_char(const char *v, size_t n, bool (*same)(char, char), size_t *starts);

/*
 * Dispatches on the pointer type of `v`, which carries the element type;
 * `same` takes two of it:
 *
 *   static bool same_parity(int a, int b) { return a % 2 == b % 2; }
 *   ...
 *   int arr[] = {3, 1, 4, 1, 5, 9, 2, 6};
 *   size_t starts[8];
 *   size_t runs = morfo_chunk_by(arr, 8, same_parity, starts);
 *
 * Every type is listed twice, once as `T *` and once as `const T *`, so
 * that cutting a const array compiles.
 */
#define morfo_chunk_by(v, n, same, starts) \
    (_Generic((v), \
        int *: morfo_chunk_by_int, \
        const int *: morfo_chunk_by_int, \
        long *: morfo_chunk_by_long, \
        const long *: morfo_chunk_by_long, \
        long long *: morfo_chunk_by_longlong, \
        const long long *: morfo_chunk_by_longlong, \
        double *: morfo_chunk_by_double, \
        const double *: morfo_chunk_by_double, \
        float *: morfo_chunk_by_float, \
        const float *: morfo_chunk_by_float, \
        char *: morfo_chunk_by_char, \
        const char *: morfo_chunk_by_char \
    )((v), (n), (same), (starts)))

#endif
