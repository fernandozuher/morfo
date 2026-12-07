/*
 * morfo_max_of and morfo_min_of against the Concern rows of "max and min":
 * ties go to the earliest, NaN follows the array form, and every argument
 * converts to the type of the first, at every arity.
 */
#include <math.h>

#include "morfo_arms.h"
#include "morfo_test.h"

#include "morfo/max.h"
#include "morfo/min.h"

static void test_ties_and_nan() {
    const double zero = 0.0, negative_zero = -0.0, nan_value = NAN, one = 1.0, two = 2.0;

    CHECK(!signbit(morfo_max_of(zero, negative_zero)));
    CHECK(signbit(morfo_max_of(negative_zero, zero)));
    CHECK(!signbit(morfo_min_of(zero, negative_zero)));
    CHECK(signbit(morfo_min_of(negative_zero, zero)));
    CHECK(!signbit(morfo_max_of(zero, negative_zero, negative_zero)));
    CHECK(signbit(morfo_max_of(negative_zero, zero, zero)));
    CHECK(!signbit(morfo_min_of(zero, negative_zero, negative_zero, zero)));
    CHECK(signbit(morfo_min_of(negative_zero, zero, zero, negative_zero)));

    /* "{NaN, 1.0, 2.0} gives NaN; {1.0, NaN, 2.0} gives 2", math.md. */
    CHECK(isnan(morfo_max_of(nan_value, one, two)));
    CHECK(morfo_max_of(one, nan_value, two) == 2.0);
    CHECK(morfo_max_of(one, two, nan_value) == 2.0);
    CHECK(morfo_max_of(one, nan_value) == 1.0);
    CHECK(isnan(morfo_min_of(nan_value, one, two)));
    CHECK(morfo_min_of(one, nan_value, two) == 1.0);
    CHECK(morfo_min_of(two, one, nan_value) == 1.0);
    CHECK(morfo_min_of(one, nan_value) == 1.0);
}

static void test_conversion_to_the_first_type() {
    /* Converted one by one to int, 2^32 is 0, so the largest is the 1. A
     * nested step in `long long` would compare 2^32 first and then narrow. */
    int zero = 0;
    long long two_to_the_32 = 4294967296LL, one = 1;
    static_assert(TYPE_IS(morfo_max_of(zero, two_to_the_32, one), int));
    CHECK(morfo_max_of(zero, two_to_the_32, one) == 1);

    const double a = 2.5, b = 2.7;
    static_assert(TYPE_IS(morfo_min_of(9, a, b), int));
    CHECK(morfo_max_of(1, a, b) == 2);
    CHECK(morfo_min_of(9, a, b) == 2);

    int i = 1, j = 2, k = 3, l = 4;
    CHECK(morfo_max_of(i++, j++, k++, l++) == 4);
    CHECK(i == 2 && j == 3 && k == 4 && l == 5);
}

int main() {
    test_ties_and_nan();
    test_conversion_to_the_first_type();
    return morfo_test_report();
}
