#include "morfo/is_sorted.h"

#include <assert.h>

/* The loop starts at 1 and looks back, so `n - 1` is never computed and
 * an empty array needs no special case. */
#define MORFO_IS_SORTED_DEFINE(suffix, T) \
    bool morfo_is_sorted_##suffix(const T *v, size_t n) { \
        assert(n == 0 || v != nullptr); \
        for (size_t i = 1; i < n; i++) { \
            if (!(v[i - 1] <= v[i])) { \
                return false; \
            } \
        } \
        return true; \
    }

MORFO_IS_SORTED_DEFINE(int, int)
MORFO_IS_SORTED_DEFINE(long, long)
MORFO_IS_SORTED_DEFINE(longlong, long long)
MORFO_IS_SORTED_DEFINE(double, double)
MORFO_IS_SORTED_DEFINE(float, float)
MORFO_IS_SORTED_DEFINE(char, char)

/* The same walk with the comparator standing in for `<=`: a pair is out
 * of order only where `cmp` puts the second strictly first. */
#define MORFO_IS_SORTED_BY_DEFINE(suffix, T) \
    bool morfo_is_sorted_by_##suffix(const T *v, size_t n, int (*cmp)(T, T)) { \
        assert(n == 0 || v != nullptr); \
        assert(cmp != nullptr); \
        for (size_t i = 1; i < n; i++) { \
            if (cmp(v[i - 1], v[i]) > 0) { \
                return false; \
            } \
        } \
        return true; \
    }

MORFO_IS_SORTED_BY_DEFINE(int, int)
MORFO_IS_SORTED_BY_DEFINE(long, long)
MORFO_IS_SORTED_BY_DEFINE(longlong, long long)
MORFO_IS_SORTED_BY_DEFINE(double, double)
MORFO_IS_SORTED_BY_DEFINE(float, float)
MORFO_IS_SORTED_BY_DEFINE(char, char)
