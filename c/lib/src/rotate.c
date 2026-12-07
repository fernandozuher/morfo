#include "morfo/rotate.h"

#include <assert.h>
#include <stdint.h>

/* The modulo is done in ptrdiff_t and only then converted, so a negative
 * `k` never reaches size_t arithmetic — where it would become a number
 * near SIZE_MAX and rotate by something nobody asked for. */
#define MORFO_ROTATE_DEFINE(suffix, T) \
    static void morfo_rotate_reverse_##suffix(T *v, size_t n) { \
        for (size_t i = 0, j = n; i + 1 < j; i++, j--) { \
            T tmp = v[i]; \
            v[i] = v[j - 1]; \
            v[j - 1] = tmp; \
        } \
    } \
    void morfo_rotate_##suffix(T *v, size_t n, ptrdiff_t k) { \
        assert(n == 0 || v != nullptr); \
        assert(n <= (size_t)PTRDIFF_MAX); \
        if (n < 2) { \
            return; \
        } \
        const ptrdiff_t length = (ptrdiff_t)n; \
        ptrdiff_t reduced = k % length; \
        if (reduced < 0) { \
            reduced += length; \
        } \
        const size_t front = (size_t)reduced; \
        if (front == 0) { \
            return; \
        } \
        morfo_rotate_reverse_##suffix(v, front); \
        morfo_rotate_reverse_##suffix(v + front, n - front); \
        morfo_rotate_reverse_##suffix(v, n); \
    }

MORFO_ROTATE_DEFINE(int, int)
MORFO_ROTATE_DEFINE(long, long)
MORFO_ROTATE_DEFINE(longlong, long long)
MORFO_ROTATE_DEFINE(double, double)
MORFO_ROTATE_DEFINE(float, float)
MORFO_ROTATE_DEFINE(char, char)
