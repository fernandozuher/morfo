#include "morfo/max_by.h"

#include <assert.h>

/* Strictly greater, so an element only displaces the running best when
 * it really beats it — which is what leaves the first of a tied run
 * standing. */
#define MORFO_MAX_BY_DEFINE(suffix, T) \
    T morfo_max_by_##suffix(const T *v, size_t n, int (*cmp)(T, T)) { \
        assert(n > 0 && v != nullptr); \
        assert(cmp != nullptr); \
        T largest = v[0]; \
        for (size_t i = 1; i < n; i++) { \
            if (cmp(v[i], largest) > 0) { \
                largest = v[i]; \
            } \
        } \
        return largest; \
    }

MORFO_MAX_BY_DEFINE(int, int)
MORFO_MAX_BY_DEFINE(long, long)
MORFO_MAX_BY_DEFINE(longlong, long long)
MORFO_MAX_BY_DEFINE(double, double)
MORFO_MAX_BY_DEFINE(float, float)
MORFO_MAX_BY_DEFINE(char, char)
