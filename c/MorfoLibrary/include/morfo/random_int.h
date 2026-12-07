#ifndef MORFO_RANDOM_INT_H
#define MORFO_RANDOM_INT_H

/*
 * A uniformly random integer in [0, n), half-open as every host's own
 * spelling is. **Precondition: n >= 1**, asserted in debug builds and
 * undefined otherwise. O(1) expected, no allocation.
 *
 * Unbiased: the draws above the largest multiple of `n` that the
 * generator covers are rejected and drawn again, and where `n` exceeds
 * RAND_MAX two or more rand() calls are combined, read as the digits of
 * one number, so every value up to the type's maximum can come up.
 *
 * The randomness is the host's own rand(), with morfo_shuffle's caveats:
 * unseeded unless the caller has called srand(), and **not** for anywhere
 * unpredictability matters.
 *
 * What this has over `rand() % n` is both halves: that is biased
 * whenever RAND_MAX + 1 is not a multiple of `n`, and never reaches past
 * RAND_MAX, which is 32767 on some platforms.
 *
 * Prefer the morfo_random_int(n) macro below over calling these
 * directly.
 */
int morfo_random_int_int(int n);
long morfo_random_int_long(long n);
long long morfo_random_int_longlong(long long n);

/*
 * Dispatches on the type of `n`, and the result is in that type:
 *
 *   int die = morfo_random_int(6) + 1;
 *   long long id = morfo_random_int(10000000000LL);
 */
#define morfo_random_int(n) \
    (_Generic((n), \
        int: morfo_random_int_int, \
        long: morfo_random_int_long, \
        long long: morfo_random_int_longlong \
    )(n))

#endif
