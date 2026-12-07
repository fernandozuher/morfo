/*
 * Each type's numeric limits, NaN, the infinities and -0.0, where the docs
 * define the behaviour, and integer overflow at the limits: every arithmetic
 * path here runs under UBSan in the sanitizer build.
 */
#include <float.h>
#include <limits.h>
#include <math.h>
#include <stdint.h>
#include <stdlib.h>

#include "morfo_arms.h"
#include "morfo_test.h"

#include "morfo/collections.h"
#include "morfo/math.h"
#include "morfo/search.h"

__extension__ typedef __int128 wide;
__extension__ typedef unsigned __int128 uwide;

static void test_sum_limits() {
    const int ints[] = {INT_MAX, INT_MAX, INT_MAX};
    CHECK(morfo_sum(ints, 3) == 3LL * INT_MAX);
    const int mins[] = {INT_MIN, INT_MIN};
    CHECK(morfo_sum(mins, 2) == 2LL * INT_MIN);
    const long longs[] = {LONG_MAX, LONG_MIN};
    CHECK(morfo_sum(longs, 2) == -1);
    const long long llongs[] = {LLONG_MAX, LLONG_MIN, 1};
    CHECK(morfo_sum(llongs, 3) == 0);
}

static void test_float_sum_special_values() {
    const float big_floats[] = {FLT_MAX, FLT_MAX};
    CHECK(morfo_sum(big_floats, 2) == 2.0 * (double)FLT_MAX);

    const double thirds[] = {0.1, 0.2, 0.3};
    CHECK(morfo_sum(thirds, 3) == 0.6);

    const double past_range[] = {DBL_MAX, DBL_MAX, -DBL_MAX};
    CHECK(isinf(morfo_sum(past_range, 3)) && morfo_sum(past_range, 3) > 0);
    const double negative_past[] = {-DBL_MAX, -DBL_MAX, DBL_MAX};
    CHECK(isinf(morfo_sum(negative_past, 3)) && morfo_sum(negative_past, 3) < 0);
    /* Inside the range the order of the values does not matter. */
    const double reachable[] = {DBL_MAX, 1.0, -DBL_MAX};
    CHECK(morfo_sum(reachable, 3) == 1.0);

    const double with_infinity[] = {INFINITY, 1.0};
    CHECK(morfo_sum(with_infinity, 2) == INFINITY);
    const double opposed[] = {INFINITY, -INFINITY};
    CHECK(isnan(morfo_sum(opposed, 2)));
    const double with_nan[] = {NAN, 1.0};
    CHECK(isnan(morfo_sum(with_nan, 2)));
    const float float_infinity[] = {INFINITY, 1.0f};
    CHECK(morfo_sum(float_infinity, 2) == INFINITY);
    const float float_nan[] = {1.0f, NAN};
    CHECK(isnan(morfo_sum(float_nan, 2)));
}

static void test_extremes_nan_and_ties() {
    const double nan_first[] = {NAN, 1.0, 2.0};
    const double nan_later[] = {1.0, NAN, 2.0};
    const double zeros[] = {0.0, -0.0};
    const double zeros_negative_first[] = {-0.0, 0.0};
    const double infinities[] = {INFINITY, 1.0, -INFINITY};
    const float float_nan_first[] = {NAN, 1.0f, 2.0f};
    const float float_nan_later[] = {1.0f, NAN, 2.0f};

    CHECK(isnan(morfo_max(nan_first, 3)));
    CHECK(morfo_max(nan_later, 3) == 2.0);
    CHECK(isnan(morfo_max(float_nan_first, 3)));
    CHECK(morfo_max(float_nan_later, 3) == 2.0f);
    CHECK(isnan(morfo_min(nan_first, 3)));
    CHECK(morfo_min(nan_later, 3) == 1.0);
    CHECK(isnan(morfo_min(float_nan_first, 3)));
    CHECK(morfo_min(float_nan_later, 3) == 1.0f);

    /* Concern "ties": visible only between 0.0 and -0.0. */
    CHECK(!signbit(morfo_max(zeros, 2)));
    CHECK(signbit(morfo_max(zeros_negative_first, 2)));
    CHECK(!signbit(morfo_min(zeros, 2)));
    CHECK(signbit(morfo_min(zeros_negative_first, 2)));

    CHECK(morfo_max(infinities, 3) == INFINITY);
    CHECK(morfo_min(infinities, 3) == -INFINITY);

    morfo_minmax_double range = morfo_minmax(nan_first, 3);
    CHECK(isnan(range.min) && isnan(range.max));
    range = morfo_minmax(nan_later, 3);
    CHECK(range.min == 1.0 && range.max == 2.0);
    range = morfo_minmax(zeros, 2);
    CHECK(!signbit(range.min) && !signbit(range.max));
    range = morfo_minmax(zeros_negative_first, 2);
    CHECK(signbit(range.min) && signbit(range.max));
    range = morfo_minmax(infinities, 3);
    CHECK(range.min == -INFINITY && range.max == INFINITY);
    morfo_minmax_float float_range = morfo_minmax(float_nan_first, 3);
    CHECK(isnan(float_range.min) && isnan(float_range.max));

    const int ints[] = {INT_MIN, INT_MAX};
    CHECK(morfo_max(ints, 2) == INT_MAX && morfo_min(ints, 2) == INT_MIN);
    const long long llongs[] = {LLONG_MAX, LLONG_MIN};
    CHECK(morfo_max(llongs, 2) == LLONG_MAX && morfo_min(llongs, 2) == LLONG_MIN);
}

static void test_float_comparisons() {
    const double nans[] = {NAN, NAN};
    const double zeros[] = {0.0, -0.0, 1.0};
    const double with_nan[] = {1.0, NAN, 2.0};
    const double nan_in_front[] = {NAN, 1.0};
    const double sorted[] = {-INFINITY, 1.0, INFINITY};

    CHECK(morfo_count(nans, 2, (double)NAN) == 0);
    CHECK(morfo_count(zeros, 3, 0.0) == 2);
    CHECK(morfo_count(zeros, 3, -0.0) == 2);

    CHECK(!morfo_is_sorted(with_nan, 3));
    CHECK(!morfo_is_sorted(nan_in_front, 2));
    CHECK(morfo_is_sorted(nans, 1));

    CHECK(morfo_lower_bound(sorted, 3, (double)INFINITY) == 2);
    CHECK(morfo_upper_bound(sorted, 3, (double)INFINITY) == 3);
    CHECK(!morfo_binary_search(nans, 2, (double)NAN));
    CHECK(!morfo_binary_search(sorted, 3, (double)NAN));
    CHECK(morfo_mismatch(nans, 2, nans, 2) == 0);
    CHECK(morfo_search(with_nan, 3, nans, 1) == 3);

    double adjacent_nans[] = {NAN, NAN, 1.0, 1.0};
    CHECK(morfo_unique(adjacent_nans, 4) == 3);
    double adjacent_zeros[] = {0.0, -0.0};
    CHECK(morfo_unique(adjacent_zeros, 2) == 1);
    CHECK(!signbit(adjacent_zeros[0]));

    /* Concern "sameness" of distinct: == in C, and the first copy stays. */
    double keep_every_nan[] = {NAN, 1.0, NAN, 1.0};
    CHECK(morfo_distinct(keep_every_nan, 4) == 3);
    CHECK(isnan(keep_every_nan[0]) && keep_every_nan[1] == 1.0 && isnan(keep_every_nan[2]));
    double first_zero[] = {-0.0, 0.0, 1.0};
    CHECK(morfo_distinct(first_zero, 3) == 2);
    CHECK(signbit(first_zero[0]));
    float float_nans[] = {NAN, NAN};
    CHECK(morfo_distinct(float_nans, 2) == 2);

    /* Merge is stable: on a tie the element of `a` comes first. */
    const double tie_a[] = {0.0};
    const double tie_b[] = {-0.0};
    double merged[2];
    CHECK(morfo_merge(tie_a, 1, tie_b, 1, merged) == 2);
    CHECK(!signbit(merged[0]) && signbit(merged[1]));

    CHECK(morfo_sign(0.0) == 0);
    CHECK(morfo_sign(-0.0) == 0);
    CHECK(morfo_sign((double)NAN) == 0);
    CHECK(morfo_sign((float)NAN) == 0);
    CHECK(morfo_sign((double)INFINITY) == 1);
    CHECK(morfo_sign(-(double)INFINITY) == -1);
    CHECK(morfo_sign(FLT_TRUE_MIN) == 1);
    CHECK(morfo_sign(-DBL_TRUE_MIN) == -1);
    CHECK(morfo_sign(INT_MIN) == -1);
    CHECK(morfo_sign(INT_MAX) == 1);
    CHECK(morfo_sign(LONG_MIN) == -1);
    CHECK(morfo_sign(LLONG_MIN) == -1);
    CHECK(morfo_sign(LLONG_MAX) == 1);
    CHECK(morfo_sign((char)0) == 0);
    CHECK(morfo_sign(CHAR_MAX) == 1);
#if CHAR_MIN < 0
    CHECK(morfo_sign(CHAR_MIN) == -1);
#endif
}

/* Unspecified order is still a promise about the memory: every element comes
 * out of the array and none is read or written outside it (the docs say each
 * loop is bounded by index). Under ASan an escape is an abort. */
static void test_nan_keeps_order_operations_inside_the_array() {
    enum { size = 37 };
    uint32_t seed = 2463534242u;
    for (int trial = 0; trial < 200; trial++) {
        double values[size];
        int finite = 0;
        for (int i = 0; i < size; i++) {
            seed ^= seed << 13;
            seed ^= seed >> 17;
            seed ^= seed << 5;
            if (seed % 3 == 0) {
                values[i] = NAN;
            } else {
                values[i] = (double)(seed % 9) - 4.0;
                finite++;
            }
        }
        double scratch[size + 1];
        scratch[size] = 1234.5;

        memcpy(scratch, values, sizeof values);
        morfo_sort(scratch, size);
        CHECK(scratch[size] == 1234.5);

        memcpy(scratch, values, sizeof values);
        double element = morfo_nth_element(scratch, size, (size_t)(trial % size));
        (void)element;
        int still_finite = 0;
        for (int i = 0; i < size; i++) {
            still_finite += !isnan(scratch[i]);
        }
        CHECK(still_finite == finite);
        CHECK(scratch[size] == 1234.5);

        double out[size + 1];
        out[size] = 9.75;
        CHECK(morfo_smallest(values, size, (size_t)(trial % size), out) == (size_t)(trial % size));
        CHECK(morfo_largest(values, size, (size_t)(trial % size), out) == (size_t)(trial % size));
        CHECK(morfo_smallest(values, size, size, out) == size);
        CHECK(out[size] == 9.75);

        double joined[2 * size + 1];
        joined[2 * size] = 3.25;
        CHECK(morfo_merge(values, size, values, size, joined) == 2 * size);
        CHECK(joined[2 * size] == 3.25);
    }
}

/* Concern "key equality": the host's own == on the key's type, as morfo_count. */
static double same_key(double x) { return x; }

static void test_unique_by_key_equality() {
    double nan_keys[] = {NAN, NAN};
    CHECK(morfo_unique_by(nan_keys, 2, same_key) == 2);
    double zero_keys[] = {0.0, -0.0, 1.0};
    CHECK(morfo_unique_by(zero_keys, 3, same_key) == 2);
    CHECK(!signbit(zero_keys[0]));
}

/* Concern "precondition" of merge, lower_bound, upper_bound and binary_search:
 * unsorted input is an unspecified answer, never a read outside the array.
 * Only the bounds of the answer are checked, and ASan covers the reads. */
static void test_unsorted_input_stays_inside() {
    enum { size = 29 };
    uint32_t seed = 88172645u;
    for (int trial = 0; trial < 500; trial++) {
        int a[size], b[size], out[2 * size];
        for (int i = 0; i < size; i++) {
            seed ^= seed << 13;
            seed ^= seed >> 17;
            seed ^= seed << 5;
            a[i] = (int)(seed % 50);
            b[size - 1 - i] = (int)(seed % 37);
        }
        CHECK(morfo_merge(a, size, b, size, out) == 2 * size);
        for (int x = -1; x < 51; x += 13) {
            CHECK(morfo_lower_bound(a, size, x) <= size);
            CHECK(morfo_upper_bound(a, size, x) <= size);
            (void)morfo_binary_search(a, size, x);
        }
    }
}

/* 1 in the middle, not 0: where plain char is unsigned, CHAR_MIN is 0. */
static void test_char_limits() {
    const char values[] = {CHAR_MIN, 1, CHAR_MAX};
    CHECK(morfo_is_sorted(values, 3));
    CHECK(morfo_lower_bound(values, 3, (char)CHAR_MAX) == 2);
    CHECK(morfo_upper_bound(values, 3, (char)CHAR_MIN) == 1);
    CHECK(morfo_binary_search(values, 3, (char)CHAR_MIN));
    CHECK(morfo_count(values, 3, (char)CHAR_MAX) == 1);
    size_t len;
    morfo_counter_entry_char *counts = morfo_counter(values, 3, &len);
    CHECK(len == 3 && counts[0].value == CHAR_MIN && counts[2].value == CHAR_MAX);
    free(counts);
}

/* gcd's sign rule and the two traps at the type's minimum. */
static void test_gcd_limits() {
    const int only_min[] = {INT_MIN};
    CHECK(morfo_gcd(only_min, 1) == INT_MIN);
    const int zero_min[] = {0, INT_MIN};
    CHECK(morfo_gcd(zero_min, 2) == INT_MIN);
    const int min_zero[] = {INT_MIN, 0};
    CHECK(morfo_gcd(min_zero, 2) == INT_MIN);
    const int min_min[] = {INT_MIN, INT_MIN};
    CHECK(morfo_gcd(min_min, 2) == INT_MIN);
    const int min_two[] = {INT_MIN, 2};
    CHECK(morfo_gcd(min_two, 2) == 2);
    const int two_min[] = {2, INT_MIN};
    CHECK(morfo_gcd(two_min, 2) == 2);
    /* `INT_MIN % -1` raises SIGFPE when it is not guarded. */
    const int min_minus_one[] = {INT_MIN, -1};
    CHECK(morfo_gcd(min_minus_one, 2) == 1);
    const int minus_one_min[] = {-1, INT_MIN};
    CHECK(morfo_gcd(minus_one_min, 2) == 1);
    const int negatives[] = {-4, 6};
    CHECK(morfo_gcd(negatives, 2) == 2);
    const int max_pair[] = {INT_MAX, INT_MAX};
    CHECK(morfo_gcd(max_pair, 2) == INT_MAX);
    const int zeros[] = {0, 0};
    CHECK(morfo_gcd(zeros, 2) == 0);

    const long long_min[] = {LONG_MIN, -1};
    CHECK(morfo_gcd(long_min, 2) == 1);
    CHECK(morfo_gcd(long_min, 1) == LONG_MIN);
    const long long llong_min[] = {LLONG_MIN, -1};
    CHECK(morfo_gcd(llong_min, 2) == 1);
    CHECK(morfo_gcd(llong_min, 1) == LLONG_MIN);
    const long long llong_min_pair[] = {LLONG_MIN, LLONG_MIN};
    CHECK(morfo_gcd(llong_min_pair, 2) == LLONG_MIN);
}

static int wrapped_int(unsigned a, unsigned b) {
    const unsigned low = a * b;
    const int as_int = (int)(low <= INT_MAX ? low : (unsigned)(low - UINT_MAX - 1));
    return as_int < 0 && as_int != INT_MIN ? -as_int : as_int;
}

/* Reference: the wrap of the docs is two's complement, then the sign rule. */
static void test_lcm_limits() {
    const int max_pair[] = {INT_MAX, INT_MAX - 1};
    CHECK(morfo_lcm(max_pair, 2) == wrapped_int((unsigned)INT_MAX, (unsigned)(INT_MAX - 1)));

    /* Reference: 2^16 and 2^16 share their whole gcd, so no wrap at all. */
    const int powers[] = {65536, 65536};
    CHECK(morfo_lcm(powers, 2) == 65536);
    const int with_zero[] = {7, 0, 9};
    CHECK(morfo_lcm(with_zero, 3) == 0);
    const int negatives[] = {-4, 6};
    CHECK(morfo_lcm(negatives, 2) == 12);

    const int only_min[] = {INT_MIN};
    CHECK(morfo_lcm(only_min, 1) == INT_MIN);
    const int min_pair[] = {INT_MIN, INT_MIN};
    CHECK(morfo_lcm(min_pair, 2) == INT_MIN);
    const int min_minus_one[] = {INT_MIN, -1};
    CHECK(morfo_lcm(min_minus_one, 2) == INT_MIN);
    const int minus_one_min[] = {-1, INT_MIN};
    CHECK(morfo_lcm(minus_one_min, 2) == INT_MIN);

    const long long llongs[] = {LLONG_MAX, LLONG_MAX - 1};
    uwide product = (uwide)(unsigned long long)LLONG_MAX * (unsigned long long)(LLONG_MAX - 1);
    long long wrapped = (long long)(unsigned long long)product;
    wrapped = wrapped < 0 && wrapped != LLONG_MIN ? -wrapped : wrapped;
    CHECK(morfo_lcm(llongs, 2) == wrapped);
    const long long llong_min[] = {LLONG_MIN, -1};
    CHECK(morfo_lcm(llong_min, 2) == LLONG_MIN);
    const long long zero_ll[] = {0};
    CHECK(morfo_lcm(zero_ll, 1) == 0);
    const long long_min[] = {LONG_MIN, -1};
    CHECK(morfo_lcm(long_min, 2) == LONG_MIN);
}

/* Every pair over the values where overflow can begin. */
#define SATURATING_SWEEP(SUFFIX, S, FIRST, LAST, ...) \
    static void sweep_##SUFFIX() { \
        const S pool[] = {__VA_ARGS__}; \
        const size_t pool_len = sizeof pool / sizeof pool[0]; \
        for (size_t i = 0; i < pool_len; i++) { \
            for (size_t j = 0; j < pool_len; j++) { \
                wide add = (wide)pool[i] + (wide)pool[j]; \
                wide sub = (wide)pool[i] - (wide)pool[j]; \
                add = add > (wide)(LAST) ? (wide)(LAST) : add < (wide)(FIRST) ? (wide)(FIRST) : add; \
                sub = sub > (wide)(LAST) ? (wide)(LAST) : sub < (wide)(FIRST) ? (wide)(FIRST) : sub; \
                CHECK((wide)morfo_saturating_add_##SUFFIX(pool[i], pool[j]) == add); \
                CHECK((wide)morfo_saturating_sub_##SUFFIX(pool[i], pool[j]) == sub); \
            } \
        } \
    }

SATURATING_SWEEP(int, int, INT_MIN, INT_MAX, INT_MIN, INT_MIN + 1, -2, -1, 0, 1, 2, INT_MAX - 1, INT_MAX)
SATURATING_SWEEP(long, long, LONG_MIN, LONG_MAX, LONG_MIN, LONG_MIN + 1, -2, -1, 0, 1, 2, LONG_MAX - 1, LONG_MAX)
SATURATING_SWEEP(longlong, long long, LLONG_MIN, LLONG_MAX, LLONG_MIN, LLONG_MIN + 1, -2, -1, 0, 1, 2, LLONG_MAX - 1, LLONG_MAX)
SATURATING_SWEEP(uint, unsigned, 0u, UINT_MAX, 0u, 1u, 2u, UINT_MAX - 1, UINT_MAX)
SATURATING_SWEEP(ulong, unsigned long, 0ul, ULONG_MAX, 0ul, 1ul, 2ul, ULONG_MAX - 1, ULONG_MAX)
SATURATING_SWEEP(ulonglong, unsigned long long, 0ull, ULLONG_MAX, 0ull, 1ull, 2ull, ULLONG_MAX - 1, ULLONG_MAX)

/*
 * A separate reference: product modulo m by doubling, which needs no integer
 * wider than 64 bits, against the library's 128-bit products.
 */
static unsigned long long mul_mod_ref(unsigned long long a, unsigned long long b, unsigned long long m) {
    unsigned long long result = 0;
    a %= m;
    while (b > 0) {
        if (b & 1) {
            result = a >= m - result ? a - (m - result) : a + result;
        }
        b >>= 1;
        a = a >= m - a ? a - (m - a) : a + a;
    }
    return result;
}

static long long mod_pow_ref(long long base, long long exp, long long mod) {
    __extension__ __int128 reduced = base % mod;
    if (reduced < 0) {
        reduced += mod;
    }
    unsigned long long b = (unsigned long long)reduced;
    unsigned long long result = 1 % (unsigned long long)mod;
    for (unsigned long long e = (unsigned long long)exp; e > 0; e >>= 1) {
        if (e & 1) {
            result = mul_mod_ref(result, b, (unsigned long long)mod);
        }
        b = mul_mod_ref(b, b, (unsigned long long)mod);
    }
    return (long long)result;
}

static void test_mod_pow_limits() {
    const long long prime_61 = (1LL << 61) - 1;

    CHECK(morfo_mod_pow(0, 0, 5) == 1);
    CHECK(morfo_mod_pow(5, 0, 1) == 0);
    CHECK(morfo_mod_pow(INT_MIN, INT_MAX, 1) == 0);

    /* -2^31 is -2 modulo 7, which is 5. */
    CHECK(morfo_mod_pow(INT_MIN, 1, 7) == 5);
    /* INT_MAX - 1 is -1 modulo INT_MAX. */
    CHECK(morfo_mod_pow(INT_MAX - 1, 2, INT_MAX) == 1);
    /* Fermat: INT_MAX is prime. */
    CHECK(morfo_mod_pow(3, INT_MAX - 1, INT_MAX) == 1);

    CHECK(morfo_mod_pow(LLONG_MAX - 1, 2LL, LLONG_MAX) == 1);
    /* 2^63 is 1 modulo 7, so -2^63 is 6. */
    CHECK(morfo_mod_pow(LLONG_MIN, 1LL, 7LL) == 6);
    /* LLONG_MIN is -(LLONG_MAX + 1), which is -1 modulo LLONG_MAX. */
    CHECK(morfo_mod_pow(LLONG_MIN, 1LL, LLONG_MAX) == LLONG_MAX - 1);
    CHECK(morfo_mod_pow(3LL, prime_61 - 1, prime_61) == 1);
    /* LLONG_MAX is odd, so 2^LLONG_MAX is 2 modulo 3. */
    CHECK(morfo_mod_pow(2LL, LLONG_MAX, 3LL) == 2);
    CHECK(morfo_mod_pow(LLONG_MAX, LLONG_MAX, LLONG_MAX) == 0);
    CHECK(morfo_mod_pow(-1LL, LLONG_MAX, LLONG_MAX) == LLONG_MAX - 1);

    uint64_t state = 0x9E3779B97F4A7C15ull;
    for (int trial = 0; trial < 2000; trial++) {
        state ^= state << 13;
        state ^= state >> 7;
        state ^= state << 17;
        const uint64_t bases = state;
        state ^= state << 13;
        state ^= state >> 7;
        state ^= state << 17;
        const uint64_t exps = state;
        state ^= state << 13;
        state ^= state >> 7;
        state ^= state << 17;
        long long mod = (long long)(state >> 1);
        mod = mod == 0 ? 1 : mod;
        const long long base = (long long)bases;
        const long long exp = (long long)(exps >> (trial % 63 + 1));
        CHECK(morfo_mod_pow(base, exp, mod) == mod_pow_ref(base, exp, mod));
    }
}

int main() {
    test_sum_limits();
    test_float_sum_special_values();
    test_extremes_nan_and_ties();
    test_float_comparisons();
    test_nan_keeps_order_operations_inside_the_array();
    test_unique_by_key_equality();
    test_unsorted_input_stays_inside();
    test_char_limits();
    test_gcd_limits();
    test_lcm_limits();
    sweep_int();
    sweep_long();
    sweep_longlong();
    sweep_uint();
    sweep_ulong();
    sweep_ulonglong();
    test_mod_pow_limits();
    return morfo_test_report();
}
