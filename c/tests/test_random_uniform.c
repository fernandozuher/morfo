/*
 * Uniformity of the random functions by a chi-squared test on a fixed seed.
 * The threshold is deliberately generous, eight standard deviations above
 * the mean of the statistic: a fixed seed means this result is reproducible,
 * and the test is for a real bias, which leaves a statistic many times this
 * large, not for a borderline one.
 */
#include <limits.h>
#include <math.h>
#include <stdint.h>
#include <stdlib.h>

#include "morfo_test.h"

#include "morfo/choice.h"
#include "morfo/random_int.h"
#include "morfo/sample.h"
#include "morfo/shuffle.h"

static double chi_squared(const long *counts, size_t bins, double expected) {
    double statistic = 0.0;
    for (size_t i = 0; i < bins; i++) {
        const double difference = (double)counts[i] - expected;
        statistic += difference * difference / expected;
    }
    return statistic;
}

static bool looks_uniform(const long *counts, size_t bins, long draws) {
    const double degrees = (double)bins - 1.0;
    const double statistic = chi_squared(counts, bins, (double)draws / (double)bins);
    const bool ok = statistic < degrees + 8.0 * sqrt(2.0 * degrees) + 20.0;
    if (!ok) {
        fprintf(stderr, "chi-squared %.1f over %zu bins (seed fixed in main)\n", statistic, bins);
    }
    return ok;
}

__extension__ typedef unsigned __int128 uwide;

/* The bucket of `value` in [0, n) among `bins`, each spanning an equal
 * share of the range; 128-bit so that n near LLONG_MAX cannot overflow. */
static size_t scaled_bucket(unsigned long long value, unsigned long long n, size_t bins) {
    return (size_t)((uwide)value * bins / n);
}

#define CHECK_RANGE_AND_UNIFORMITY(T, n, draws) \
    do { \
        enum { bins = 32 }; \
        long high[bins] = {0}; \
        long low[bins] = {0}; \
        bool in_range = true; \
        for (long drawn = 0; drawn < (draws); drawn++) { \
            const T value = morfo_random_int((T)(n)); \
            in_range = in_range && value >= 0 && value < (T)(n); \
            high[scaled_bucket((unsigned long long)value, (unsigned long long)(n), bins)]++; \
            low[(unsigned long long)value % bins]++; \
        } \
        CHECK(in_range); \
        CHECK(looks_uniform(high, bins, draws)); \
        CHECK(looks_uniform(low, bins, draws)); \
    } while (0)

static void test_random_int() {
    enum { draws = 64000 };
    long small[6] = {0};
    long seven[7] = {0};
    for (long drawn = 0; drawn < 60000; drawn++) {
        small[morfo_random_int(6)]++;
    }
    CHECK(looks_uniform(small, 6, 60000));
    for (long drawn = 0; drawn < 70000; drawn++) {
        seven[morfo_random_int(7)]++;
    }
    CHECK(looks_uniform(seven, 7, 70000));
    for (int drawn = 0; drawn < 1000; drawn++) {
        CHECK(morfo_random_int(1) == 0);
    }

    /* `rand() % n` gives the low half of this range twice the share. */
    const long long two_thirds_of_range = (long long)(RAND_MAX / 3 * 2);
    if (two_thirds_of_range <= INT_MAX) {
        long halves[2] = {0};
        for (long drawn = 0; drawn < 90000; drawn++) {
            halves[morfo_random_int((int)two_thirds_of_range) >= (int)two_thirds_of_range / 2]++;
        }
        CHECK(looks_uniform(halves, 2, 90000));
    }

    /* The type's own limits, and past what one rand() can cover. */
    CHECK_RANGE_AND_UNIFORMITY(int, INT_MAX, draws);
    CHECK_RANGE_AND_UNIFORMITY(long, (long)RAND_MAX + 1L, draws);
    CHECK_RANGE_AND_UNIFORMITY(long, (long)RAND_MAX * 2L + 3L, draws);
    CHECK_RANGE_AND_UNIFORMITY(long, 1L << 40, draws);
    CHECK_RANGE_AND_UNIFORMITY(long long, 3LL << 40, draws);
    CHECK_RANGE_AND_UNIFORMITY(long long, (1LL << 62) + 11LL, draws);
    CHECK_RANGE_AND_UNIFORMITY(long long, LLONG_MAX, draws);
}

static size_t permutation_rank(const int *v, size_t n) {
    size_t rank = 0;
    for (size_t i = 0; i < n; i++) {
        size_t smaller_after = 0;
        for (size_t j = i + 1; j < n; j++) {
            smaller_after += v[j] < v[i];
        }
        rank = rank * (n - i) + smaller_after;
    }
    return rank;
}

static void test_shuffle() {
    enum { bins = 120, trials = 120000 };
    long counts[bins] = {0};
    for (long trial = 0; trial < trials; trial++) {
        int v[] = {0, 1, 2, 3, 4};
        morfo_shuffle(v, 5);
        counts[permutation_rank(v, 5)]++;
    }
    CHECK(looks_uniform(counts, bins, trials));
}

static void test_sample() {
    enum { n = 6, k = 3, subsets = 20, trials = 60000 };
    const int v[n] = {1 << 0, 1 << 1, 1 << 2, 1 << 3, 1 << 4, 1 << 5};
    long by_mask[64] = {0};
    long positions[n] = {0};
    bool in_input_order = true;
    for (long trial = 0; trial < trials; trial++) {
        int out[k];
        morfo_sample(v, n, out, k);
        int mask = 0;
        for (size_t i = 0; i < k; i++) {
            mask |= out[i];
            in_input_order = in_input_order && (i == 0 || out[i - 1] < out[i]);
            for (int p = 0; p < n; p++) {
                positions[p] += (out[i] == (1 << p));
            }
        }
        by_mask[mask]++;
    }
    CHECK(in_input_order);

    long subset_counts[subsets];
    size_t filled = 0;
    bool only_real_subsets = true;
    for (int mask = 0; mask < 64; mask++) {
        int bits = 0;
        for (int b = 0; b < 6; b++) {
            bits += (mask >> b) & 1;
        }
        if (bits == k) {
            subset_counts[filled++] = by_mask[mask];
        } else {
            only_real_subsets = only_real_subsets && by_mask[mask] == 0;
        }
    }
    CHECK(filled == subsets);
    CHECK(only_real_subsets);
    CHECK(looks_uniform(subset_counts, subsets, trials));
    CHECK(looks_uniform(positions, n, trials * k));
}

static void test_choice() {
    enum { small = 7, draws = 70000 };
    const int v[small] = {0, 1, 2, 3, 4, 5, 6};
    long counts[small] = {0};
    for (long drawn = 0; drawn < draws; drawn++) {
        counts[morfo_choice(v, small)]++;
    }
    CHECK(looks_uniform(counts, small, draws));

    enum { wide_n = 1009 };
    int wide[wide_n];
    long wide_counts[wide_n];
    for (int i = 0; i < wide_n; i++) {
        wide[i] = i;
        wide_counts[i] = 0;
    }
    for (long drawn = 0; drawn < 504500; drawn++) {
        wide_counts[morfo_choice(wide, wide_n)]++;
    }
    CHECK(looks_uniform(wide_counts, wide_n, 504500));
}

/* Concern "randomness": no seeding parameter, and the host's own rand(). */
static void test_seed_is_the_hosts() {
    srand(20261109u);
    int first[8];
    int v[8] = {0, 1, 2, 3, 4, 5, 6, 7};
    morfo_shuffle(v, 8);
    memcpy(first, v, sizeof first);
    const int a = morfo_random_int(1000000);

    srand(20261109u);
    int w[8] = {0, 1, 2, 3, 4, 5, 6, 7};
    morfo_shuffle(w, 8);
    const int b = morfo_random_int(1000000);
    CHECK_EQ_ARRAY(w, first, 8);
    CHECK(a == b);
}

int main() {
    srand(12345u);
    test_random_int();
    test_shuffle();
    test_sample();
    test_choice();
    test_seed_is_the_hosts();
    return morfo_test_report();
}
