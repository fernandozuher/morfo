#include "morfo/nth_element.h"

#include <assert.h>

#include "morfo/sort.h"

/* Below this many elements an insertion sort settles the range faster
 * than another round of partitioning would. */
#define MORFO_NTH_ELEMENT_SMALL 16

/* 2·⌊log₂ n⌋, the number of partitioning rounds allowed before the rest
 * of the range is sorted instead. */
static size_t morfo_nth_element_depth(size_t n) {
    size_t levels = 0;
    while (n > 1) {
        n >>= 1;
        levels++;
    }
    return 2 * levels;
}

/*
 * The loop narrows [lo, hi), always a range holding position k:
 *
 *  - the pivot is a *copy* of the median of v[lo], v[mid] and v[hi - 1],
 *    so it stays fixed while the elements move under it;
 *  - the partition is the three-way one (Dijkstra's Dutch flag), leaving
 *    [lo, lt) below the pivot, [lt, gt) neither below nor above it and
 *    [gt, hi) above it. The element the pivot was copied from compares
 *    neither below nor above it — a NaN included — so the middle part is
 *    never empty and every round shrinks the range;
 *  - every scan is bounded by `i < gt`, never by a comparison finding a
 *    sentinel, which is what keeps a NaN from walking off the array.
 */
#define MORFO_NTH_ELEMENT_DEFINE(suffix, T) \
    static T morfo_nth_element_median3_##suffix(T a, T b, T c) { \
        if (a < b) { \
            return b < c ? b : (a < c ? c : a); \
        } \
        return a < c ? a : (b < c ? c : b); \
    } \
    T morfo_nth_element_##suffix(T *v, size_t n, size_t k) { \
        assert(n > 0 && v != nullptr); \
        assert(k < n); \
        size_t lo = 0; \
        size_t hi = n; \
        size_t depth = morfo_nth_element_depth(n); \
        while (hi - lo > MORFO_NTH_ELEMENT_SMALL) { \
            if (depth == 0) { \
                morfo_sort_##suffix(v + lo, hi - lo); \
                return v[k]; \
            } \
            depth--; \
            T pivot = morfo_nth_element_median3_##suffix(v[lo], v[lo + (hi - lo) / 2], \
                                                         v[hi - 1]); \
            size_t lt = lo; \
            size_t gt = hi; \
            size_t i = lo; \
            while (i < gt) { \
                if (v[i] < pivot) { \
                    T held = v[i]; \
                    v[i] = v[lt]; \
                    v[lt] = held; \
                    lt++; \
                    i++; \
                } else if (v[i] > pivot) { \
                    gt--; \
                    T held = v[i]; \
                    v[i] = v[gt]; \
                    v[gt] = held; \
                } else { \
                    i++; \
                } \
            } \
            if (k < lt) { \
                hi = lt; \
            } else if (k >= gt) { \
                lo = gt; \
            } else { \
                return v[k]; \
            } \
        } \
        for (size_t i = lo + 1; i < hi; i++) { \
            T held = v[i]; \
            size_t j = i; \
            while (j > lo && v[j - 1] > held) { \
                v[j] = v[j - 1]; \
                j--; \
            } \
            v[j] = held; \
        } \
        return v[k]; \
    }

MORFO_NTH_ELEMENT_DEFINE(int, int)
MORFO_NTH_ELEMENT_DEFINE(long, long)
MORFO_NTH_ELEMENT_DEFINE(longlong, long long)
MORFO_NTH_ELEMENT_DEFINE(double, double)
MORFO_NTH_ELEMENT_DEFINE(float, float)
