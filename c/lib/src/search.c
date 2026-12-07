#include "morfo/search.h"

#include <assert.h>

/* `i + m <= n` rather than `i <= n - m`: the subtraction is size_t and
 * wraps to a huge number when `sub` is longer than `v`, which the early
 * return above rules out — but the loop is written not to depend on it. */
#define MORFO_SEARCH_DEFINE(suffix, T) \
    size_t morfo_search_##suffix(const T *v, size_t n, const T *sub, size_t m) { \
        assert(n == 0 || v != nullptr); \
        assert(m == 0 || sub != nullptr); \
        if (m == 0) { \
            return 0; \
        } \
        if (m > n) { \
            return n; \
        } \
        for (size_t i = 0; i + m <= n; i++) { \
            size_t j = 0; \
            while (j < m && v[i + j] == sub[j]) { \
                j++; \
            } \
            if (j == m) { \
                return i; \
            } \
        } \
        return n; \
    }

MORFO_SEARCH_DEFINE(int, int)
MORFO_SEARCH_DEFINE(long, long)
MORFO_SEARCH_DEFINE(longlong, long long)
MORFO_SEARCH_DEFINE(double, double)
MORFO_SEARCH_DEFINE(float, float)
MORFO_SEARCH_DEFINE(char, char)
