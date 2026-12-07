#include "morfo/sign.h"

/* Both comparisons are evaluated either way and the result is their
 * difference, so there is no branch for a predictor to miss. */
#define MORFO_SIGN_DEFINE(suffix, T) \
    int morfo_sign_##suffix(T n) { \
        return (n > 0) - (n < 0); \
    }

MORFO_SIGN_DEFINE(int, int)
MORFO_SIGN_DEFINE(long, long)
MORFO_SIGN_DEFINE(longlong, long long)
MORFO_SIGN_DEFINE(double, double)
MORFO_SIGN_DEFINE(float, float)
MORFO_SIGN_DEFINE(char, char)
