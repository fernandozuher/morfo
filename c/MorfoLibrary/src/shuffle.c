#include "morfo/shuffle.h"

#include <assert.h>

#include "random.h"

/* Back to front, and the draw is over [0, i + 1] so that an element may
 * stay where it is — the two details the forward, modulo-drawing fold
 * gets wrong. `n < 2` is checked before the loop because `n - 1` on an
 * empty array is size_t arithmetic and lands at SIZE_MAX. */
#define MORFO_SHUFFLE_DEFINE(suffix, T) \
    void morfo_shuffle_##suffix(T *v, size_t n) { \
        assert(n == 0 || v != nullptr); \
        if (n < 2) { \
            return; \
        } \
        for (size_t i = n - 1; i > 0; i--) { \
            const size_t j = morfo_random_below_(i + 1); \
            T tmp = v[i]; \
            v[i] = v[j]; \
            v[j] = tmp; \
        } \
    }

MORFO_SHUFFLE_DEFINE(int, int)
MORFO_SHUFFLE_DEFINE(long, long)
MORFO_SHUFFLE_DEFINE(longlong, long long)
MORFO_SHUFFLE_DEFINE(double, double)
MORFO_SHUFFLE_DEFINE(float, float)
MORFO_SHUFFLE_DEFINE(char, char)
