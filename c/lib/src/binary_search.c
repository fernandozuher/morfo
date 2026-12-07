#include "morfo/binary_search.h"

#include <assert.h>

#include "morfo/lower_bound.h"

/* The lower bound is the one place `x` can be if it is there at all: every
 * element before it is less than `x`. So one more comparison settles it,
 * guarded by `i < n`, the bound past every element. */
#define MORFO_BINARY_SEARCH_DEFINE(suffix, T) \
    bool morfo_binary_search_##suffix(const T *v, size_t n, T x) { \
        assert(n == 0 || v != nullptr); \
        size_t i = morfo_lower_bound_##suffix(v, n, x); \
        return i < n && v[i] == x; \
    }

MORFO_BINARY_SEARCH_DEFINE(int, int)
MORFO_BINARY_SEARCH_DEFINE(long, long)
MORFO_BINARY_SEARCH_DEFINE(longlong, long long)
MORFO_BINARY_SEARCH_DEFINE(double, double)
MORFO_BINARY_SEARCH_DEFINE(float, float)
MORFO_BINARY_SEARCH_DEFINE(char, char)
