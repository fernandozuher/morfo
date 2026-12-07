#include "morfo/merge.h"

#include <assert.h>

/* `b[j] < a[i]` and not `<=`: on a tie the element of `a` goes first,
 * which is what makes the merge stable. Once either side runs out the
 * other is copied as it stands — each loop is bounded by its own index,
 * so an unsorted input changes the order and nothing else. */
#define MORFO_MERGE_DEFINE(suffix, T) \
    size_t morfo_merge_##suffix(const T *a, size_t n, const T *b, size_t m, T *out) { \
        assert(n == 0 || a != nullptr); \
        assert(m == 0 || b != nullptr); \
        assert(n + m == 0 || out != nullptr); \
        size_t i = 0; \
        size_t j = 0; \
        size_t w = 0; \
        while (i < n && j < m) { \
            if (b[j] < a[i]) { \
                out[w++] = b[j++]; \
            } else { \
                out[w++] = a[i++]; \
            } \
        } \
        while (i < n) { \
            out[w++] = a[i++]; \
        } \
        while (j < m) { \
            out[w++] = b[j++]; \
        } \
        return w; \
    }

MORFO_MERGE_DEFINE(int, int)
MORFO_MERGE_DEFINE(long, long)
MORFO_MERGE_DEFINE(longlong, long long)
MORFO_MERGE_DEFINE(double, double)
MORFO_MERGE_DEFINE(float, float)
