#include "morfo/take_while.h"

#include <assert.h>

#define MORFO_TAKE_WHILE_DEFINE(suffix, T) \
    size_t morfo_take_while_##suffix(const T *v, size_t n, bool (*pred)(T)) { \
        assert(n == 0 || v != nullptr); \
        assert(pred != nullptr); \
        size_t taken = 0; \
        while (taken < n && pred(v[taken])) { \
            taken++; \
        } \
        return taken; \
    }

MORFO_TAKE_WHILE_DEFINE(int, int)
MORFO_TAKE_WHILE_DEFINE(long, long)
MORFO_TAKE_WHILE_DEFINE(longlong, long long)
MORFO_TAKE_WHILE_DEFINE(double, double)
MORFO_TAKE_WHILE_DEFINE(float, float)
MORFO_TAKE_WHILE_DEFINE(char, char)
