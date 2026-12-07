/*
 * "The true sum rounded once": morfo_sum's double and float arms against a
 * separate reference, a two's-complement fixed-point integer wide enough for
 * every double, rounded to nearest with ties to even by reading the bits.
 */
#include <float.h>
#include <math.h>
#include <stdint.h>

#include "morfo_test.h"

#include "morfo/sum.h"

enum { BIT_OFFSET = 1074, WORD_COUNT = (1074 + 1024 + 96) / 32 };

typedef struct {
    uint32_t word[WORD_COUNT];
} fixed_point;

static void fixed_add(fixed_point *total, double x) {
    const bool negative = signbit(x);
    int exponent;
    uint64_t mantissa = (uint64_t)ldexp(frexp(fabs(x), &exponent), 53);
    exponent -= 53;
    while (exponent < -BIT_OFFSET) {
        mantissa >>= 1;
        exponent++;
    }
    const int position = exponent + BIT_OFFSET;
    const int shift = position % 32;
    size_t at = (size_t)(position / 32);
    const uint64_t low = mantissa << shift;
    const uint64_t high = shift == 0 ? 0 : mantissa >> (64 - shift);
    const uint32_t parts[3] = {(uint32_t)low, (uint32_t)(low >> 32), (uint32_t)high};
    uint64_t carry = 0;
    for (size_t i = 0; at < WORD_COUNT; i++, at++) {
        const uint64_t part = i < 3 ? parts[i] : 0;
        if (negative) {
            const uint64_t subtract = part + carry;
            carry = subtract > total->word[at] ? 1 : 0;
            total->word[at] = (uint32_t)(total->word[at] - subtract);
        } else {
            const uint64_t sum = (uint64_t)total->word[at] + part + carry;
            total->word[at] = (uint32_t)sum;
            carry = sum >> 32;
        }
    }
}

static double fixed_round(const fixed_point *total) {
    fixed_point magnitude = *total;
    const bool negative = (magnitude.word[WORD_COUNT - 1] >> 31) != 0;
    if (negative) {
        uint64_t carry = 1;
        for (size_t i = 0; i < WORD_COUNT; i++) {
            const uint64_t flipped = (uint64_t)(uint32_t)~magnitude.word[i] + carry;
            magnitude.word[i] = (uint32_t)flipped;
            carry = flipped >> 32;
        }
    }
    int top = -1;
    for (int i = WORD_COUNT * 32 - 1; i >= 0; i--) {
        if ((magnitude.word[i / 32] >> (i % 32)) & 1) {
            top = i;
            break;
        }
    }
    if (top < 0) {
        return 0.0;
    }
    uint64_t mantissa = 0;
    bool round_bit = false;
    bool sticky = false;
    const int first_kept = top - 52;
    for (int i = top; i >= first_kept && i >= 0; i--) {
        mantissa = (mantissa << 1) | ((magnitude.word[i / 32] >> (i % 32)) & 1);
    }
    if (first_kept > 0) {
        round_bit = ((magnitude.word[(first_kept - 1) / 32] >> ((first_kept - 1) % 32)) & 1) != 0;
        for (int i = first_kept - 2; i >= 0 && !sticky; i--) {
            sticky = ((magnitude.word[i / 32] >> (i % 32)) & 1) != 0;
        }
        if (round_bit && (sticky || (mantissa & 1))) {
            mantissa++;
        }
    }
    const int low_exponent = (first_kept > 0 ? first_kept : 0) - BIT_OFFSET;
    const double result = ldexp((double)mantissa, low_exponent);
    return negative ? -result : result;
}

static double reference_sum(const double *v, size_t n) {
    fixed_point total = {{0}};
    for (size_t i = 0; i < n; i++) {
        if (v[i] != 0.0) {
            fixed_add(&total, v[i]);
        }
    }
    return fixed_round(&total);
}

static uint64_t rng_state;

static uint64_t next_random() {
    rng_state ^= rng_state << 13;
    rng_state ^= rng_state >> 7;
    rng_state ^= rng_state << 17;
    return rng_state;
}

static double random_double(int low_exponent, int high_exponent) {
    const double mantissa = (double)(int64_t)(next_random() >> 11);
    const int exponent = low_exponent + (int)(next_random() % (uint64_t)(high_exponent - low_exponent + 1));
    const double magnitude = ldexp(mantissa, exponent - 53);
    return (next_random() & 1) ? magnitude : -magnitude;
}

static void check_case(const double *values, size_t n, const char *kind, uint64_t seed, int trial) {
    const double expected = reference_sum(values, n);
    const double actual = morfo_sum(values, n);
    const bool same = actual == expected;
    if (!same) {
        fprintf(stderr, "%s: seed %llu trial %d: %.17g, expected %.17g\n", kind, (unsigned long long)seed,
                trial, actual, expected);
    }
    morfo_test_record(same, __FILE__, __LINE__, kind);
}

static void test_hand_written_ties() {
    const double two_m53 = ldexp(1.0, -53);
    const double two_m106 = ldexp(1.0, -106);

    /* Exactly halfway: ties go to the even neighbour, here 1.0. */
    const double even[] = {1.0, two_m53};
    CHECK(morfo_sum(even, 2) == 1.0);
    /* The value below it breaks the tie upward. */
    const double up[] = {1.0, two_m53, two_m106};
    CHECK(morfo_sum(up, 3) == nextafter(1.0, 2.0));
    /* And downward, the same two partials with the small one negative. */
    const double down[] = {1.0, two_m53, -two_m106};
    CHECK(morfo_sum(down, 3) == 1.0);
    /* Halfway from an odd mantissa rounds up to the even one. */
    const double odd[] = {1.0 + 2.0 * two_m53, two_m53};
    CHECK(morfo_sum(odd, 2) == 1.0 + 4.0 * two_m53);
    /* The classic loss of a plain loop. */
    const double loss[] = {1e16, 1.0, -1e16};
    CHECK(morfo_sum(loss, 3) == 1.0);
    /* The smallest subnormal is added exactly. */
    const double tiny[] = {DBL_TRUE_MIN, DBL_TRUE_MIN};
    CHECK(morfo_sum(tiny, 2) == 2.0 * DBL_TRUE_MIN);
}

static void test_seeded_against_reference() {
    enum { trials = 3000, longest = 48 };
    const struct {
        const char *kind;
        int low;
        int high;
    } ranges[] = {{"narrow", -8, 8}, {"mixed", -120, 120}, {"full range", -1074, 1000}};
    for (size_t r = 0; r < sizeof ranges / sizeof ranges[0]; r++) {
        const uint64_t seed = 0x123456789ABCDEFull + r;
        rng_state = seed;
        for (int trial = 0; trial < trials; trial++) {
            double values[longest];
            const size_t n = 1 + (size_t)(next_random() % longest);
            for (size_t i = 0; i < n; i++) {
                values[i] = random_double(ranges[r].low, ranges[r].high);
            }
            /* Half the trials cancel most of the sum, where a plain loop rounds worst. */
            if (trial % 2 == 0 && n % 2 == 0) {
                for (size_t i = n / 2; i < n; i++) {
                    values[i] = -values[i - n / 2] * (i % 3 == 0 ? 1.0 : (1.0 + DBL_EPSILON));
                }
            }
            check_case(values, n, ranges[r].kind, seed, trial);
        }
    }
}

static void test_float_arm_against_reference() {
    const uint64_t seed = 0xDEADBEEFCAFE1ull;
    rng_state = seed;
    for (int trial = 0; trial < 3000; trial++) {
        float values[32];
        double as_doubles[32];
        const size_t n = 1 + (size_t)(next_random() % 32);
        for (size_t i = 0; i < n; i++) {
            const uint32_t bits = (uint32_t)next_random();
            values[i] = ldexpf((float)(bits >> 8), (int)(next_random() % 100) - 50);
            values[i] = (next_random() & 1) ? values[i] : -values[i];
            as_doubles[i] = values[i];
        }
        const double expected = reference_sum(as_doubles, n);
        CHECK(morfo_sum(values, n) == expected);
    }
}

/* Every bit position of a double in turn: the case that fills the expansion. */
static void test_bit_positions() {
    enum { positions = 1074 + 900 };
    static double each_bit[positions];
    for (int i = 0; i < positions; i++) {
        each_bit[i] = ldexp(1.0, i - 1074);
    }
    check_case(each_bit, positions, "every bit position", 0, 0);

    double spaced[positions / 54 + 1];
    size_t count = 0;
    for (int i = 0; i < positions; i += 54) {
        spaced[count++] = ldexp(1.0, i - 1074);
    }
    check_case(spaced, count, "spaced bit positions", 0, 0);

    for (size_t i = positions - 1; i > 0; i -= 3) {
        const double held = each_bit[i];
        each_bit[i] = each_bit[(i * 7) % (size_t)positions];
        each_bit[(i * 7) % (size_t)positions] = held;
        if (i < 3) {
            break;
        }
    }
    check_case(each_bit, positions, "every bit position, shuffled", 0, 0);
}

int main() {
    test_hand_written_ties();
    test_seeded_against_reference();
    test_float_arm_against_reference();
    test_bit_positions();
    return morfo_test_report();
}
