#include "morfo/counter.h"

#include <assert.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>

#include "alloc.h"

/* Sort a copy, then run-length encode it. The copy is what keeps the
 * caller's array untouched, and it is freed before this returns, so the
 * one allocation the caller inherits is the entry array itself.
 *
 * The two passes share one predicate, `sorted[i] != sorted[i - 1]`, so
 * the number of entries counted is exactly the number written however
 * the comparisons behave — which matters for the float arms, where a NaN
 * differs from itself and qsort's order around it is unspecified.
 *
 * The comparator is (x > y) - (x < y) rather than a subtraction, for the
 * overflow reason morfo_sort's carries; it is repeated here because
 * sort.c's are static to that file and morfo_sort has no char arm. It puts
 * a NaN after every number: left to `>` and `<` alone a NaN compares equal
 * to everything, so qsort may leave it inside a run of equal numbers, which
 * would then be counted as two runs. */
#define MORFO_COUNTER_NEVER_NAN(x) ((void) (x), false)

#define MORFO_COUNTER_DEFINE(suffix, T, IS_NAN) \
    static int morfo_counter_cmp_##suffix(const void *a, const void *b) { \
        T x = *(const T *) a; \
        T y = *(const T *) b; \
        const bool x_nan = IS_NAN(x); \
        const bool y_nan = IS_NAN(y); \
        if (x_nan || y_nan) { \
            return (int) x_nan - (int) y_nan; \
        } \
        return (x > y) - (x < y); \
    } \
    morfo_counter_entry_##suffix *morfo_counter_##suffix(const T *v, size_t n, size_t *out_len) { \
        assert(n == 0 || v != nullptr); \
        assert(out_len != nullptr); \
        if (n == 0) { \
            *out_len = 0; \
            return nullptr; \
        } \
        T *sorted = morfo_alloc_exact(n, sizeof(T)); \
        memcpy(sorted, v, n * sizeof(T)); \
        qsort(sorted, n, sizeof(T), morfo_counter_cmp_##suffix); \
        size_t distinct = 1; \
        for (size_t i = 1; i < n; i++) { \
            if (sorted[i] != sorted[i - 1]) { \
                distinct++; \
            } \
        } \
        morfo_counter_entry_##suffix *entries = \
            morfo_alloc_exact(distinct, sizeof(morfo_counter_entry_##suffix)); \
        size_t at = 0; \
        entries[0].value = sorted[0]; \
        entries[0].count = 1; \
        for (size_t i = 1; i < n; i++) { \
            if (sorted[i] != sorted[i - 1]) { \
                at++; \
                entries[at].value = sorted[i]; \
                entries[at].count = 1; \
            } else { \
                entries[at].count++; \
            } \
        } \
        assert(at + 1 == distinct); \
        free(sorted); \
        *out_len = distinct; \
        return entries; \
    } \
    size_t morfo_counter_get_##suffix(const morfo_counter_entry_##suffix *entries, size_t len, \
                                      T value) { \
        assert(len == 0 || entries != nullptr); \
        size_t lo = 0; \
        size_t hi = len; \
        while (lo < hi) { \
            size_t mid = lo + (hi - lo) / 2; \
            if (entries[mid].value < value) { \
                lo = mid + 1; \
            } else { \
                hi = mid; \
            } \
        } \
        return lo < len && entries[lo].value == value ? entries[lo].count : 0; \
    }

MORFO_COUNTER_DEFINE(int, int, MORFO_COUNTER_NEVER_NAN)
MORFO_COUNTER_DEFINE(long, long, MORFO_COUNTER_NEVER_NAN)
MORFO_COUNTER_DEFINE(longlong, long long, MORFO_COUNTER_NEVER_NAN)
MORFO_COUNTER_DEFINE(double, double, isnan)
MORFO_COUNTER_DEFINE(float, float, isnan)
MORFO_COUNTER_DEFINE(char, char, MORFO_COUNTER_NEVER_NAN)
