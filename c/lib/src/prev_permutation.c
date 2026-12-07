#include "morfo/prev_permutation.h"

#include <assert.h>

/* morfo_next_permutation's walk with the comparison turned around: the
 * last position whose element is larger than the one after it, swapped
 * with the largest element to its right that it still beats, and the
 * ascending tail reversed into the largest one. */
#define MORFO_PREV_PERMUTATION_DEFINE(suffix, T) \
    static void morfo_prev_permutation_reverse_##suffix(T *v, size_t n) { \
        for (size_t i = 0, j = n; i + 1 < j; i++, j--) { \
            T tmp = v[i]; \
            v[i] = v[j - 1]; \
            v[j - 1] = tmp; \
        } \
    } \
    bool morfo_prev_permutation_##suffix(T *v, size_t n) { \
        assert(n == 0 || v != nullptr); \
        if (n < 2) { \
            return false; \
        } \
        size_t tail = n - 1; \
        while (tail > 0 && !(v[tail - 1] > v[tail])) { \
            tail--; \
        } \
        if (tail == 0) { \
            morfo_prev_permutation_reverse_##suffix(v, n); \
            return false; \
        } \
        const size_t pivot = tail - 1; \
        size_t predecessor = n - 1; \
        while (!(v[pivot] > v[predecessor])) { \
            predecessor--; \
        } \
        T tmp = v[pivot]; \
        v[pivot] = v[predecessor]; \
        v[predecessor] = tmp; \
        morfo_prev_permutation_reverse_##suffix(v + tail, n - tail); \
        return true; \
    }

MORFO_PREV_PERMUTATION_DEFINE(int, int)
MORFO_PREV_PERMUTATION_DEFINE(long, long)
MORFO_PREV_PERMUTATION_DEFINE(longlong, long long)
MORFO_PREV_PERMUTATION_DEFINE(double, double)
MORFO_PREV_PERMUTATION_DEFINE(float, float)
MORFO_PREV_PERMUTATION_DEFINE(char, char)
