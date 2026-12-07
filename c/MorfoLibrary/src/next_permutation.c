#include "morfo/next_permutation.h"

#include <assert.h>

/* Walk back to the last position whose element is smaller than the one
 * after it, swap it with the smallest element to its right that still
 * beats it, and reverse the tail — which is descending at that point, so
 * reversing it makes the smallest tail rather than sorting it. */
#define MORFO_NEXT_PERMUTATION_DEFINE(suffix, T) \
    static void morfo_next_permutation_reverse_##suffix(T *v, size_t n) { \
        for (size_t i = 0, j = n; i + 1 < j; i++, j--) { \
            T tmp = v[i]; \
            v[i] = v[j - 1]; \
            v[j - 1] = tmp; \
        } \
    } \
    bool morfo_next_permutation_##suffix(T *v, size_t n) { \
        assert(n == 0 || v != nullptr); \
        if (n < 2) { \
            return false; \
        } \
        size_t tail = n - 1; \
        while (tail > 0 && !(v[tail - 1] < v[tail])) { \
            tail--; \
        } \
        if (tail == 0) { \
            morfo_next_permutation_reverse_##suffix(v, n); \
            return false; \
        } \
        const size_t pivot = tail - 1; \
        size_t successor = n - 1; \
        while (!(v[pivot] < v[successor])) { \
            successor--; \
        } \
        T tmp = v[pivot]; \
        v[pivot] = v[successor]; \
        v[successor] = tmp; \
        morfo_next_permutation_reverse_##suffix(v + tail, n - tail); \
        return true; \
    }

MORFO_NEXT_PERMUTATION_DEFINE(int, int)
MORFO_NEXT_PERMUTATION_DEFINE(long, long)
MORFO_NEXT_PERMUTATION_DEFINE(longlong, long long)
MORFO_NEXT_PERMUTATION_DEFINE(double, double)
MORFO_NEXT_PERMUTATION_DEFINE(float, float)
MORFO_NEXT_PERMUTATION_DEFINE(char, char)
