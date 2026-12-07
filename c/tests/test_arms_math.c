/*
 * Every _Generic arm of morfo/math.h. Numeric boundaries are in
 * test_boundaries.c and morfo_random_int in the random tests.
 */
#include <limits.h>

#include "morfo_arms.h"
#include "morfo_test.h"

#include "morfo/math.h"

#define T int
#define SUFFIX int
#define SUM_RESULT long long
#include "arms_math.inc"
#undef T
#undef SUFFIX
#undef SUM_RESULT

#define T long
#define SUFFIX long
#define SUM_RESULT long long
#include "arms_math.inc"
#undef T
#undef SUFFIX
#undef SUM_RESULT

#define T long long
#define SUFFIX longlong
#define SUM_RESULT long long
#include "arms_math.inc"
#undef T
#undef SUFFIX
#undef SUM_RESULT

#define T double
#define SUFFIX double
#define SUM_RESULT double
#include "arms_math.inc"
#undef T
#undef SUFFIX
#undef SUM_RESULT

#define T float
#define SUFFIX float
#define SUM_RESULT double
#include "arms_math.inc"
#undef T
#undef SUFFIX
#undef SUM_RESULT

#define T char
#define SUFFIX char
#define IS_CHAR
#include "arms_math.inc"
#undef T
#undef SUFFIX
#undef IS_CHAR

static void test_gcd_lcm_arms() {
    int ints[] = {12, 18};
    const int const_ints[] = {12, 18};
    long longs[] = {12, 18};
    const long const_longs[] = {12, 18};
    long long llongs[] = {12, 18};
    const long long const_llongs[] = {12, 18};

    static_assert(TYPE_IS(morfo_gcd(ints, 2), int));
    static_assert(TYPE_IS(morfo_gcd(const_longs, 2), long));
    static_assert(TYPE_IS(morfo_gcd(llongs, 2), long long));
    static_assert(TYPE_IS(morfo_lcm(ints, 2), int));
    static_assert(TYPE_IS(morfo_lcm(const_longs, 2), long));
    static_assert(TYPE_IS(morfo_lcm(llongs, 2), long long));

    CHECK(morfo_gcd(ints, 2) == 6);
    CHECK(morfo_gcd(const_ints, 2) == 6);
    CHECK(morfo_gcd(longs, 2) == 6);
    CHECK(morfo_gcd(const_longs, 2) == 6);
    CHECK(morfo_gcd(llongs, 2) == 6);
    CHECK(morfo_gcd(const_llongs, 2) == 6);
    CHECK(morfo_gcd(ints, 0) == 0);
    CHECK(morfo_lcm(ints, 2) == 36);
    CHECK(morfo_lcm(const_ints, 2) == 36);
    CHECK(morfo_lcm(longs, 2) == 36);
    CHECK(morfo_lcm(const_longs, 2) == 36);
    CHECK(morfo_lcm(llongs, 2) == 36);
    CHECK(morfo_lcm(const_llongs, 2) == 36);
    CHECK(morfo_lcm(ints, 0) == 1);
    CHECK(ints[0] == 12 && ints[1] == 18);
}

static void test_sign_arms() {
    int i = -7;
    long l = LONG_MAX;
    long long ll = LLONG_MIN;
    double d = 0.5;
    float f = -0.25f;
    char c = 'a';

    static_assert(TYPE_IS(morfo_sign(i), int));
    static_assert(TYPE_IS(morfo_sign(l), int));
    static_assert(TYPE_IS(morfo_sign(ll), int));
    static_assert(TYPE_IS(morfo_sign(d), int));
    static_assert(TYPE_IS(morfo_sign(f), int));
    static_assert(TYPE_IS(morfo_sign(c), int));

    /* LONG_MAX truncated to int is -1 and 0.5 truncated to int is 0, so a
     * call dispatched to the wrong arm would give a different answer. */
    CHECK(morfo_sign(i) == -1);
    CHECK(morfo_sign(l) == 1);
    CHECK(morfo_sign(ll) == -1);
    CHECK(morfo_sign(d) == 1);
    CHECK(morfo_sign(f) == -1);
    CHECK(morfo_sign(c) == 1);

    int calls = 0;
    CHECK(morfo_sign(++calls) == 1);
    CHECK(calls == 1);
}

static void test_saturating_arms() {
    int i = INT_MAX;
    long l = LONG_MAX;
    long long ll = LLONG_MAX;
    unsigned u = UINT_MAX;
    unsigned long ul = ULONG_MAX;
    unsigned long long ull = ULLONG_MAX;

    static_assert(TYPE_IS(morfo_saturating_add(i, 1), int));
    static_assert(TYPE_IS(morfo_saturating_add(l, 1L), long));
    static_assert(TYPE_IS(morfo_saturating_add(ll, 1LL), long long));
    static_assert(TYPE_IS(morfo_saturating_add(u, 1u), unsigned));
    static_assert(TYPE_IS(morfo_saturating_add(ul, 1ul), unsigned long));
    static_assert(TYPE_IS(morfo_saturating_add(ull, 1ull), unsigned long long));
    static_assert(TYPE_IS(morfo_saturating_sub(i, 1), int));
    static_assert(TYPE_IS(morfo_saturating_sub(l, 1L), long));
    static_assert(TYPE_IS(morfo_saturating_sub(ll, 1LL), long long));
    static_assert(TYPE_IS(morfo_saturating_sub(u, 1u), unsigned));
    static_assert(TYPE_IS(morfo_saturating_sub(ul, 1ul), unsigned long));
    static_assert(TYPE_IS(morfo_saturating_sub(ull, 1ull), unsigned long long));

    CHECK(morfo_saturating_add(i, 1) == INT_MAX);
    CHECK(morfo_saturating_add(l, 1L) == LONG_MAX);
    CHECK(morfo_saturating_add(ll, 1LL) == LLONG_MAX);
    CHECK(morfo_saturating_add(u, 1u) == UINT_MAX);
    CHECK(morfo_saturating_add(ul, 1ul) == ULONG_MAX);
    CHECK(morfo_saturating_add(ull, 1ull) == ULLONG_MAX);

    i = INT_MIN;
    l = LONG_MIN;
    ll = LLONG_MIN;
    u = 0u;
    ul = 0ul;
    ull = 0ull;
    CHECK(morfo_saturating_sub(i, 1) == INT_MIN);
    CHECK(morfo_saturating_sub(l, 1L) == LONG_MIN);
    CHECK(morfo_saturating_sub(ll, 1LL) == LLONG_MIN);
    CHECK(morfo_saturating_sub(u, 1u) == 0u);
    CHECK(morfo_saturating_sub(ul, 1ul) == 0ul);
    CHECK(morfo_saturating_sub(ull, 1ull) == 0ull);

    int a = 1, b = 2;
    CHECK(morfo_saturating_add(a++, b++) == 3);
    CHECK(a == 2 && b == 3);
    CHECK(morfo_saturating_sub(a++, b++) == -1);
    CHECK(a == 3 && b == 4);

    /* The header: `b` converts to the type of `a`, the wider one first. */
    long long wide = 1;
    int narrow = 1;
    static_assert(TYPE_IS(morfo_saturating_add(wide, narrow), long long));
    CHECK(morfo_saturating_add(wide, narrow) == 2);
}

static void test_mod_pow_arms() {
    int b = 2, e = 10, m = 1000;
    static_assert(TYPE_IS(morfo_mod_pow(b, e, m), int));
    static_assert(TYPE_IS(morfo_mod_pow(2L, 10L, 1000L), long));
    static_assert(TYPE_IS(morfo_mod_pow(2LL, 10LL, 1000LL), long long));
    CHECK(morfo_mod_pow(b, e, m) == 24);
    CHECK(morfo_mod_pow(2L, 10L, 1000L) == 24L);
    CHECK(morfo_mod_pow(2LL, 10LL, 1000LL) == 24LL);
    CHECK(morfo_mod_pow(-2, 3, 5) == 2);
    CHECK(morfo_mod_pow(-2L, 3L, 5L) == 2L);
    CHECK(morfo_mod_pow(-2LL, 3LL, 5LL) == 2LL);

    int x = 3, y = 4, z = 5;
    CHECK(morfo_mod_pow(x++, y++, z++) == 1);
    CHECK(x == 4 && y == 5 && z == 6);
}

/* Concern "result type" of max and min: the type of the first argument. */
static void test_scalar_conversion() {
    int one = 1, two = 2;
    double one_and_half = 1.5, two_and_half = 2.5;
    static_assert(TYPE_IS(morfo_max_of(one, two_and_half), int));
    static_assert(TYPE_IS(morfo_max_of(two_and_half, one), double));
    static_assert(TYPE_IS(morfo_min_of(two, one_and_half), int));
    static_assert(TYPE_IS(morfo_min_of(one_and_half, two), double));
    CHECK(morfo_max_of(one, two_and_half) == 2);
    CHECK(morfo_max_of(two_and_half, one) == 2.5);
    CHECK(morfo_min_of(two, one_and_half) == 1);
    CHECK(morfo_min_of(one_and_half, two) == 1.5);

    int i = 1, j = 2, k = 3;
    CHECK(morfo_max_of(i++, j++, k++) == 3);
    CHECK(i == 2 && j == 3 && k == 4);
    CHECK(morfo_min_of(i++, j++, k++) == 2);
    CHECK(i == 3 && j == 4 && k == 5);
}

static int largest_magnitude_calls;

static int by_magnitude(int a, int b) {
    largest_magnitude_calls++;
    const int x = a < 0 ? -a : a;
    const int y = b < 0 ? -b : b;
    return (x > y) - (x < y);
}

/* Concern "ties" of max_by and min_by: the first of the equal elements. */
static void test_by_ties() {
    const int values[] = {-3, 3, 1, -1};
    CHECK(morfo_max_by(values, 4, by_magnitude) == -3);
    CHECK(morfo_min_by(values, 4, by_magnitude) == 1);
    const int only[] = {-9};
    largest_magnitude_calls = 0;
    CHECK(morfo_max_by(only, 1, by_magnitude) == -9);
    CHECK(morfo_min_by(only, 1, by_magnitude) == -9);
    CHECK(largest_magnitude_calls == 0);
}

int main() {
    arm_int();
    arm_long();
    arm_longlong();
    arm_double();
    arm_float();
    arm_char();
    test_gcd_lcm_arms();
    test_sign_arms();
    test_saturating_arms();
    test_mod_pow_arms();
    test_scalar_conversion();
    test_by_ties();
    return morfo_test_report();
}
