#include "morfo/partition.h"

#include <assert.h>

/* Stable partition with no buffer: partition each half, then rotate the
 * middle so the right half's kept elements move in front of the left
 * half's rejected ones. The rotation is the three-reversal one
 * morfo_rotate uses. `pred` is called only in the one-element base case,
 * so exactly once per element however deep the recursion goes. */
#define MORFO_PARTITION_DEFINE(suffix, T) \
    static void morfo_partition_reverse_##suffix(T *v, size_t n) { \
        for (size_t i = 0, j = n; i + 1 < j; i++, j--) { \
            T tmp = v[i]; \
            v[i] = v[j - 1]; \
            v[j - 1] = tmp; \
        } \
    } \
    static size_t morfo_partition_run_##suffix(T *v, size_t n, bool (*pred)(T)) { \
        if (n == 0) { \
            return 0; \
        } \
        if (n == 1) { \
            return pred(v[0]) ? 1 : 0; \
        } \
        const size_t half = n / 2; \
        const size_t kept_left = morfo_partition_run_##suffix(v, half, pred); \
        const size_t kept_right = morfo_partition_run_##suffix(v + half, n - half, pred); \
        const size_t rejected_left = half - kept_left; \
        morfo_partition_reverse_##suffix(v + kept_left, rejected_left); \
        morfo_partition_reverse_##suffix(v + half, kept_right); \
        morfo_partition_reverse_##suffix(v + kept_left, rejected_left + kept_right); \
        return kept_left + kept_right; \
    } \
    size_t morfo_partition_##suffix(T *v, size_t n, bool (*pred)(T)) { \
        assert(n == 0 || v != nullptr); \
        assert(pred != nullptr); \
        return morfo_partition_run_##suffix(v, n, pred); \
    }

MORFO_PARTITION_DEFINE(int, int)
MORFO_PARTITION_DEFINE(long, long)
MORFO_PARTITION_DEFINE(longlong, long long)
MORFO_PARTITION_DEFINE(double, double)
MORFO_PARTITION_DEFINE(float, float)
MORFO_PARTITION_DEFINE(char, char)
