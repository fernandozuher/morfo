#ifndef MORFO_RANDOM_H
#define MORFO_RANDOM_H

/*
 * The unbiased draw shared by shuffle.c, sample.c, choice.c and
 * random_int.c. Not in include/:
 * this is an implementation detail, like tokenizer.h and alloc.h, and is
 * not reachable by consumers.
 */

#include <assert.h>
#include <limits.h>
#include <stdint.h>
#include <stdlib.h>

/*
 * A uniform value in [0, bound), from the host's own rand().
 *
 * rand() % bound is the spelling the hand-written fold reaches for, and
 * it is biased: rand() gives one of RAND_MAX + 1 values, so unless
 * `bound` divides that count exactly, the low residues get one extra
 * value each and come up more often. Across a shuffle that leans the
 * result toward the early elements. This draws into a range that is a
 * whole multiple of `bound` instead and redraws on the leftover tail —
 * an expected fraction of one extra draw, and no bias at all.
 *
 * Draws are combined when a single rand() cannot cover `bound`: RAND_MAX
 * is only guaranteed to be 32767, which is smaller than plenty of real
 * arrays, and random_int's long long arm asks for up to LLONG_MAX.
 *
 * There is no seeding parameter here or in the functions that call it.
 * The module takes the host's default generator, so a caller who wants a
 * different sequence calls srand() themselves — and one who needs
 * unpredictability wants a different library.
 */
/* C23's own 128-bit integer, as in mod_pow.c. An implementation need not
 * go that wide; GCC and Clang do on every 64-bit target the port builds
 * on. */
static_assert(BITINT_MAXWIDTH >= 128, "morfo's random draws are combined in 128 bits");
typedef unsigned _BitInt(128) morfo_random_u128_;

static inline unsigned long long morfo_random_below_ull_(unsigned long long bound) {
    assert(bound > 0);
    if (bound == 1) {
        return 0;
    }

    const unsigned long long draw_range = (unsigned long long)RAND_MAX + 1u;

    /* One rand() covers the bound: every index shuffle, sample and
     * choice ask for in practice. */
    if (bound <= draw_range) {
        const unsigned long long limit = draw_range - draw_range % bound;
        for (;;) {
            const unsigned long long value = (unsigned long long)rand();
            if (value < limit) {
                return value % bound;
            }
        }
    }

    /* Several draws, read as the digits of one number in base
     * draw_range. The range they cover is a power of draw_range, which
     * for a bound near the top of 64 bits passes 64 bits itself — so it
     * is counted in 128, where (RAND_MAX + 1) to any power that reaches
     * 2^64 still fits. */
    morfo_random_u128_ range = draw_range;
    size_t draws = 1;
    while (range < bound) {
        range *= draw_range;
        draws++;
    }
    const morfo_random_u128_ limit = range - range % bound;
    for (;;) {
        morfo_random_u128_ value = 0;
        for (size_t drawn = 0; drawn < draws; drawn++) {
            /* Two statements, not `value * draw_range + digit`: GCC's
             * -Wsign-conversion misreads that mix of widths. */
            const unsigned long long digit = (unsigned long long)rand();
            value = value * draw_range;
            value = value + digit;
        }
        if (value < limit) {
            return (unsigned long long)(value % bound);
        }
    }
}

/* The size_t spelling shuffle, sample and choice draw indices with.
 * size_t is never wider than unsigned long long, so the one function
 * above serves both, and an index below RAND_MAX + 1 is drawn exactly as
 * it was before random_int needed the wider range. */
static_assert(SIZE_MAX <= ULLONG_MAX, "size_t wider than unsigned long long");

static inline size_t morfo_random_below_(size_t bound) {
    return (size_t)morfo_random_below_ull_(bound);
}

#endif
