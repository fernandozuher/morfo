/*
 * "A NaN sorts after every number." Left to `>` and `<` alone a NaN compares
 * equal to everything, which is not an order qsort may be handed: the
 * numbers on either side of a NaN were left out of order.
 */
#include <math.h>
#include <stddef.h>

#include "morfo_test.h"

#include "morfo/sort.h"

/* The numbers ascending, then nothing but NaNs. */
#define DEFINE_NUMBERS_THEN_NANS(suffix, T) \
    static bool numbers_then_nans_##suffix(const T *v, size_t n, size_t nans) { \
        const size_t numbers = n - nans; \
        for (size_t i = 0; i < n; i++) { \
            if (isnan(v[i]) != (i >= numbers)) { \
                return false; \
            } \
            if (i > 0 && i < numbers && v[i - 1] > v[i]) { \
                return false; \
            } \
        } \
        return true; \
    }

DEFINE_NUMBERS_THEN_NANS(double, double)
DEFINE_NUMBERS_THEN_NANS(float, float)

static void test_one_nan_among_numbers() {
    double values[] = {3.0, NAN, 1.0, 2.0};
    morfo_sort(values, 4);
    CHECK(values[0] == 1.0 && values[1] == 2.0 && values[2] == 3.0);
    CHECK(isnan(values[3]));
}

static void test_infinity_stands_before_a_nan() {
    double values[] = {INFINITY, NAN, -INFINITY, 0.0, NAN, INFINITY};
    morfo_sort(values, 6);
    CHECK(values[0] == -INFINITY && values[1] == 0.0);
    CHECK(values[2] == INFINITY && values[3] == INFINITY);
    CHECK(isnan(values[4]) && isnan(values[5]));
}

static void test_only_nans() {
    float values[] = {NAN, NAN, NAN};
    morfo_sort(values, 3);
    CHECK(numbers_then_nans_float(values, 3, 3));
}

/* Every third, fifth or seventh position a NaN, in arrays of every length
 * up to 200, descending otherwise: qsort's small-array and large-array
 * paths both meet one. */
static void test_nans_at_every_spacing() {
    for (size_t step = 3; step <= 7; step += 2) {
        for (size_t n = 1; n <= 200; n++) {
            double d[200];
            float f[200];
            size_t nans = 0;
            for (size_t i = 0; i < n; i++) {
                const bool nan = i % step == 1;
                nans += nan;
                d[i] = nan ? (double) NAN : (double) ((n - i) * 7 % 31);
                f[i] = (float) d[i];
            }
            morfo_sort(d, n);
            morfo_sort(f, n);
            CHECK(numbers_then_nans_double(d, n, nans));
            CHECK(numbers_then_nans_float(f, n, nans));
        }
    }
}

int main() {
    test_one_nan_among_numbers();
    test_infinity_stands_before_a_nan();
    test_only_nans();
    test_nans_at_every_spacing();
    return morfo_test_report();
}
