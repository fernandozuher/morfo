/*
 * "Each NaN in the input becomes an entry of its own" says what happens to
 * the NaNs. It does not let a NaN split the run of another value: the count
 * of a number is its count, wherever the NaNs fall.
 */
#include <math.h>
#include <stdlib.h>

#include "morfo_test.h"

#include "morfo/counter.h"

static void test_double_runs() {
    const double values[] = {1.0, NAN, 1.0, NAN, 2.0, 1.0};
    size_t len;
    morfo_counter_entry_double *counts = morfo_counter(values, 6, &len);
    CHECK(len == 4);
    size_t nan_entries = 0;
    for (size_t i = 0; i < len; i++) {
        if (isnan(counts[i].value)) {
            CHECK(counts[i].count == 1);
            nan_entries++;
        } else if (counts[i].value == 1.0) {
            CHECK(counts[i].count == 3);
        } else {
            CHECK(counts[i].value == 2.0 && counts[i].count == 1);
        }
    }
    CHECK(nan_entries == 2);
    CHECK(morfo_counter_get(counts, len, 1.0) == 3);
    CHECK(morfo_counter_get(counts, len, 2.0) == 1);
    CHECK(morfo_counter_get(counts, len, (double)NAN) == 0);
    free(counts);
}

static void test_float_runs() {
    const float values[] = {2.0f, NAN, 2.0f, NAN, 1.0f};
    size_t len;
    morfo_counter_entry_float *counts = morfo_counter(values, 5, &len);
    CHECK(len == 4);
    CHECK(morfo_counter_get(counts, len, 2.0f) == 2);
    CHECK(morfo_counter_get(counts, len, 1.0f) == 1);
    free(counts);
}

static void test_negative_zero_is_the_same_value() {
    const double zeros[] = {0.0, -0.0};
    size_t len;
    morfo_counter_entry_double *counts = morfo_counter(zeros, 2, &len);
    CHECK(len == 1 && counts[0].count == 2);
    free(counts);
}

int main() {
    test_double_runs();
    test_float_runs();
    test_negative_zero_is_the_same_value();
    return morfo_test_report();
}
