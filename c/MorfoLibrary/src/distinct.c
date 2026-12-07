#include "morfo/distinct.h"

#include <assert.h>
#include <math.h>
#include <stdlib.h>

#include "alloc.h"

/* The kept indices go back into ascending order with qsort, which needs
 * no view of `v` for that: indices are distinct, so this order is total. */
static int morfo_distinct_cmp_index(const void *a, const void *b) {
    size_t x = *(const size_t *) a;
    size_t y = *(const size_t *) b;
    return (x > y) - (x < y);
}

/* The integer arms have no NaN; spelling it as `x != x` instead would
 * draw GCC's self-comparison warning on them. */
#define MORFO_DISTINCT_NEVER_NAN(x) ((void) (x), false)

/*
 * - `before` is the order the index heapsort uses: by value, a NaN after
 *   every number, then by position. It is total — no two indices compare
 *   equal — so a run of equal values comes out together with its first
 *   occurrence at its head.
 * - The runs are read with ==, the sameness the header promises, against
 *   the element just before: a NaN differs from every element, so each
 *   one is a run of its own and stays.
 * - The compaction reads v[idx[j]] after writing v[0 .. j - 1]: the kept
 *   indices ascend and are distinct, so idx[j] >= j and that element has
 *   not been overwritten yet.
 */
#define MORFO_DISTINCT_DEFINE(suffix, T, IS_NAN) \
    static bool morfo_distinct_before_##suffix(const T *v, size_t a, size_t b) { \
        T x = v[a]; \
        T y = v[b]; \
        bool x_nan = IS_NAN(x); \
        bool y_nan = IS_NAN(y); \
        if (x_nan != y_nan) { \
            return y_nan; \
        } \
        if (!x_nan && x != y) { \
            return x < y; \
        } \
        return a < b; \
    } \
    static void morfo_distinct_sift_##suffix(const T *v, size_t *idx, size_t root, size_t len) { \
        for (;;) { \
            size_t child = 2 * root + 1; \
            if (child >= len) { \
                return; \
            } \
            if (child + 1 < len && morfo_distinct_before_##suffix(v, idx[child], idx[child + 1])) { \
                child++; \
            } \
            if (!morfo_distinct_before_##suffix(v, idx[root], idx[child])) { \
                return; \
            } \
            size_t held = idx[root]; \
            idx[root] = idx[child]; \
            idx[child] = held; \
            root = child; \
        } \
    } \
    size_t morfo_distinct_##suffix(T *v, size_t n) { \
        assert(n == 0 || v != nullptr); \
        if (n < 2) { \
            return n; \
        } \
        size_t *idx = morfo_alloc_exact(n, sizeof(size_t)); \
        for (size_t i = 0; i < n; i++) { \
            idx[i] = i; \
        } \
        for (size_t root = n / 2; root-- > 0;) { \
            morfo_distinct_sift_##suffix(v, idx, root, n); \
        } \
        for (size_t end = n - 1; end > 0; end--) { \
            size_t held = idx[0]; \
            idx[0] = idx[end]; \
            idx[end] = held; \
            morfo_distinct_sift_##suffix(v, idx, 0, end); \
        } \
        size_t kept = 1; \
        size_t previous = idx[0]; \
        for (size_t i = 1; i < n; i++) { \
            size_t current = idx[i]; \
            if (!(v[current] == v[previous])) { \
                idx[kept] = current; \
                kept++; \
            } \
            previous = current; \
        } \
        qsort(idx, kept, sizeof(size_t), morfo_distinct_cmp_index); \
        for (size_t j = 0; j < kept; j++) { \
            v[j] = v[idx[j]]; \
        } \
        free(idx); \
        return kept; \
    }

MORFO_DISTINCT_DEFINE(int, int, MORFO_DISTINCT_NEVER_NAN)
MORFO_DISTINCT_DEFINE(long, long, MORFO_DISTINCT_NEVER_NAN)
MORFO_DISTINCT_DEFINE(longlong, long long, MORFO_DISTINCT_NEVER_NAN)
MORFO_DISTINCT_DEFINE(double, double, isnan)
MORFO_DISTINCT_DEFINE(float, float, isnan)
