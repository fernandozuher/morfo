#include "morfo/random_int.h"

#include <assert.h>

#include "random.h"

/* `n` is positive, so it converts to unsigned long long exactly, and the
 * draw is below it, so it converts back to T exactly. */
#define MORFO_RANDOM_INT_DEFINE(suffix, T) \
    T morfo_random_int_##suffix(T n) { \
        assert(n >= 1 && "morfo_random_int: n must be at least 1"); \
        return (T) morfo_random_below_ull_((unsigned long long) n); \
    }

MORFO_RANDOM_INT_DEFINE(int, int)
MORFO_RANDOM_INT_DEFINE(long, long)
MORFO_RANDOM_INT_DEFINE(longlong, long long)
