#include "morfo/drop_while.h"

#include <assert.h>

/* The same scan morfo_take_while runs, written out rather than
 * delegated: the two are one answer with two readings, and a call
 * through the other would put a name in the stack trace that the caller
 * did not write. */
#define MORFO_DROP_WHILE_DEFINE(suffix, T) \
    size_t morfo_drop_while_##suffix(const T *v, size_t n, bool (*pred)(T)) { \
        assert(n == 0 || v != nullptr); \
        assert(pred != nullptr); \
        size_t dropped = 0; \
        while (dropped < n && pred(v[dropped])) { \
            dropped++; \
        } \
        return dropped; \
    }

MORFO_DROP_WHILE_DEFINE(int, int)
MORFO_DROP_WHILE_DEFINE(long, long)
MORFO_DROP_WHILE_DEFINE(longlong, long long)
MORFO_DROP_WHILE_DEFINE(double, double)
MORFO_DROP_WHILE_DEFINE(float, float)
MORFO_DROP_WHILE_DEFINE(char, char)
