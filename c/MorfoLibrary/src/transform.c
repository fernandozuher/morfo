#include "morfo/transform.h"

#include <assert.h>

#define MORFO_TRANSFORM_DEFINE(suffix, T) \
    T *morfo_transform_##suffix(T *v, size_t n, T (*f)(T)) { \
        assert(n == 0 || v != nullptr); \
        assert(f != nullptr); \
        for (size_t i = 0; i < n; i++) { \
            v[i] = f(v[i]); \
        } \
        return v; \
    }

MORFO_TRANSFORM_DEFINE(int, int)
MORFO_TRANSFORM_DEFINE(long, long)
MORFO_TRANSFORM_DEFINE(longlong, long long)
MORFO_TRANSFORM_DEFINE(double, double)
MORFO_TRANSFORM_DEFINE(float, float)
MORFO_TRANSFORM_DEFINE(char, char)
