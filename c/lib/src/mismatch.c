#include "morfo/mismatch.h"

#include <assert.h>

#define MORFO_MISMATCH_DEFINE(suffix, T) \
    size_t morfo_mismatch_##suffix(const T *a, size_t n, const T *b, size_t m) { \
        assert(n == 0 || a != nullptr); \
        assert(m == 0 || b != nullptr); \
        const size_t shorter = n < m ? n : m; \
        size_t i = 0; \
        while (i < shorter && a[i] == b[i]) { \
            i++; \
        } \
        return i; \
    }

MORFO_MISMATCH_DEFINE(int, int)
MORFO_MISMATCH_DEFINE(long, long)
MORFO_MISMATCH_DEFINE(longlong, long long)
MORFO_MISMATCH_DEFINE(double, double)
MORFO_MISMATCH_DEFINE(float, float)
MORFO_MISMATCH_DEFINE(char, char)
