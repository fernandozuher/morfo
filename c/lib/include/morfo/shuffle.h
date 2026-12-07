#ifndef MORFO_SHUFFLE_H
#define MORFO_SHUFFLE_H

#include <stddef.h>

/*
 * Puts the first `n` values of `v` into a uniformly random order, in
 * place. Fisher–Yates, walked back to front: every one of the n!
 * orderings is equally likely. An empty array and a single element are
 * left alone. O(n) swaps, no allocation.
 *
 * The randomness is the host's own rand(), so the sequence repeats from
 * run to run unless the caller has called srand() — and it is **not**
 * suitable anywhere unpredictability matters.
 *
 * What this has over the four-line fold is the draw. rand() % (i + 1) is
 * biased toward the low indices whenever RAND_MAX + 1 is not a multiple
 * of i + 1, which it usually is not; morfo draws by rejection instead,
 * so the distribution really is uniform. The other trap is the direction
 * — the forward version of the loop is a classic wrong shuffle, and does
 * not produce every ordering with equal probability.
 *
 * Prefer the morfo_shuffle(v, n) macro below over calling these
 * directly.
 */
void morfo_shuffle_int(int *v, size_t n);
void morfo_shuffle_long(long *v, size_t n);
void morfo_shuffle_longlong(long long *v, size_t n);
void morfo_shuffle_double(double *v, size_t n);
void morfo_shuffle_float(float *v, size_t n);
void morfo_shuffle_char(char *v, size_t n);

/*
 * Dispatches on the pointer type of `v`, which carries the element type.
 * No const arms — shuffling writes to `v`, same as morfo_sort.
 *
 *   size_t n;
 *   int *deck = morfo_readln(int, &n);
 *   morfo_shuffle(deck, n);
 */
#define morfo_shuffle(v, n) \
    (_Generic((v), \
        int *: morfo_shuffle_int, \
        long *: morfo_shuffle_long, \
        long long *: morfo_shuffle_longlong, \
        double *: morfo_shuffle_double, \
        float *: morfo_shuffle_float, \
        char *: morfo_shuffle_char \
    )((v), (n)))

#endif
