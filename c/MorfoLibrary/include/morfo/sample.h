#ifndef MORFO_SAMPLE_H
#define MORFO_SAMPLE_H

#include <stddef.h>

/*
 * Copies `k` of the first `n` values of `v` into `out`, chosen without
 * replacement, every k-element subset equally likely. `k` must be at
 * most `n` — a sample larger than the population is a caller's error,
 * asserted — and `k == 0` writes nothing. `out` is the caller's buffer,
 * of room for `k`, so this allocates nothing and there is nothing to
 * free.
 *
 * **`v` is never reordered.** That is the whole difference from the fold
 * this replaces: shuffling the array and taking the front of it samples
 * correctly and rearranges the caller's data on the way, which is a side
 * effect nothing in the call says it has.
 *
 * The elements arrive in the order they sit in `v`: the *subset* is
 * uniform, its order is not shuffled. Selection sampling — one pass,
 * deciding each element against how many are left — so O(n) draws and
 * O(1) space. The randomness is the host's own rand(), with the same
 * caveats as morfo_shuffle: unseeded by default, and not for anywhere
 * unpredictability matters.
 *
 * Prefer the morfo_sample(v, n, out, k) macro below over calling these
 * directly.
 */
void morfo_sample_int(const int *v, size_t n, int *out, size_t k);
void morfo_sample_long(const long *v, size_t n, long *out, size_t k);
void morfo_sample_longlong(const long long *v, size_t n, long long *out, size_t k);
void morfo_sample_double(const double *v, size_t n, double *out, size_t k);
void morfo_sample_float(const float *v, size_t n, float *out, size_t k);
void morfo_sample_char(const char *v, size_t n, char *out, size_t k);

/*
 * Dispatches on the pointer type of `v`, which carries the element type;
 * `out` has to hold the same type:
 *
 *   size_t n;
 *   int *arr = morfo_readln(int, &n);
 *   int chosen[3];
 *   morfo_sample(arr, n, chosen, 3);
 *
 * Every type is listed twice, once as `T *` and once as `const T *`, so
 * that sampling a const array compiles — `out` is written to and is
 * never const.
 */
#define morfo_sample(v, n, out, k) \
    (_Generic((v), \
        int *: morfo_sample_int, \
        const int *: morfo_sample_int, \
        long *: morfo_sample_long, \
        const long *: morfo_sample_long, \
        long long *: morfo_sample_longlong, \
        const long long *: morfo_sample_longlong, \
        double *: morfo_sample_double, \
        const double *: morfo_sample_double, \
        float *: morfo_sample_float, \
        const float *: morfo_sample_float, \
        char *: morfo_sample_char, \
        const char *: morfo_sample_char \
    )((v), (n), (out), (k)))

#endif
