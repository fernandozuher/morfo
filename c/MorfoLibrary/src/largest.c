#include "morfo/largest.h"

#include <assert.h>
#include <stdlib.h>
#include <string.h>

#include "alloc.h"
#include "morfo/nth_element.h"
#include "morfo/sort.h"

/* Reverses out[0 .. len) in place: the largest are selected and sorted
 * ascending, as morfo_smallest's are, and turned round at the end. */
#define MORFO_LARGEST_REVERSE(T, out, len) \
    for (size_t lo = 0, hi = (len); lo + 1 < hi; lo++, hi--) { \
        T held = (out)[lo]; \
        (out)[lo] = (out)[hi - 1]; \
        (out)[hi - 1] = held; \
    }

/*
 * - `k >= n` needs no selection: `out` is the copy, sorted and turned.
 * - Otherwise morfo_nth_element at `n - k` leaves nothing smaller than
 *   copy[n - k] after it, so copy[n - k .. n) are the k largest. `k` is
 *   at least 1 there, so `n - k` is a position inside the array.
 */
#define MORFO_LARGEST_DEFINE(suffix, T) \
    size_t morfo_largest_##suffix(const T *v, size_t n, size_t k, T *out) { \
        assert(n == 0 || v != nullptr); \
        if (k > n) { \
            k = n; \
        } \
        if (k == 0) { \
            return 0; \
        } \
        assert(out != nullptr); \
        if (k == n) { \
            memcpy(out, v, n * sizeof(T)); \
            morfo_sort_##suffix(out, n); \
            MORFO_LARGEST_REVERSE(T, out, n) \
            return n; \
        } \
        T *copy = morfo_alloc_exact(n, sizeof(T)); \
        memcpy(copy, v, n * sizeof(T)); \
        morfo_nth_element_##suffix(copy, n, n - k); \
        morfo_sort_##suffix(copy + (n - k), k); \
        memcpy(out, copy + (n - k), k * sizeof(T)); \
        free(copy); \
        MORFO_LARGEST_REVERSE(T, out, k) \
        return k; \
    }

MORFO_LARGEST_DEFINE(int, int)
MORFO_LARGEST_DEFINE(long, long)
MORFO_LARGEST_DEFINE(longlong, long long)
MORFO_LARGEST_DEFINE(double, double)
MORFO_LARGEST_DEFINE(float, float)
