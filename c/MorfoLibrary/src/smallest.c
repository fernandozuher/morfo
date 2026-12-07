#include "morfo/smallest.h"

#include <assert.h>
#include <stdlib.h>
#include <string.h>

#include "alloc.h"
#include "morfo/nth_element.h"
#include "morfo/sort.h"

/*
 * - `k >= n` needs no selection: every element is kept, so `out` (which
 *   then has room for `n`) is the copy, sorted where it stands.
 * - Otherwise morfo_nth_element at `k` leaves nothing greater than
 *   copy[k] before it, so copy[0 .. k) are the k smallest, and only
 *   those are sorted.
 */
#define MORFO_SMALLEST_DEFINE(suffix, T) \
    size_t morfo_smallest_##suffix(const T *v, size_t n, size_t k, T *out) { \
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
            return n; \
        } \
        T *copy = morfo_alloc_exact(n, sizeof(T)); \
        memcpy(copy, v, n * sizeof(T)); \
        morfo_nth_element_##suffix(copy, n, k); \
        morfo_sort_##suffix(copy, k); \
        memcpy(out, copy, k * sizeof(T)); \
        free(copy); \
        return k; \
    }

MORFO_SMALLEST_DEFINE(int, int)
MORFO_SMALLEST_DEFINE(long, long)
MORFO_SMALLEST_DEFINE(longlong, long long)
MORFO_SMALLEST_DEFINE(double, double)
MORFO_SMALLEST_DEFINE(float, float)
