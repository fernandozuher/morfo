/*
 * The draw itself, with rand() replaced by a script: which values are
 * rejected, how many draws are spent, and how they combine past RAND_MAX.
 * A definition of rand in this file binds in place of the C library's for the
 * static libmorfo, which is the only caller in this program.
 */
#include <limits.h>
#include <stddef.h>
#include <stdlib.h>

#include "morfo_test.h"

#include "morfo/choice.h"
#include "morfo/random_int.h"
#include "morfo/sample.h"
#include "morfo/shuffle.h"

enum { longest_script = 64 };

static int script[longest_script];
static size_t script_length;
static size_t script_at;
static bool ran_out;

int rand() {
    if (script_at >= script_length) {
        ran_out = true;
        return 0;
    }
    return script[script_at++];
}

static void play(const int *values, size_t count) {
    memcpy(script, values, count * sizeof *values);
    script_length = count;
    script_at = 0;
    ran_out = false;
}

#define PLAY(...) \
    play((const int[]){__VA_ARGS__}, sizeof((const int[]){__VA_ARGS__}) / sizeof(int))

#define DRAW_RANGE ((unsigned long long)RAND_MAX + 1ull)

static void test_rejection_above_the_largest_multiple() {
    for (int n = 2; n <= 48; n++) {
        const unsigned long long limit = DRAW_RANGE - DRAW_RANGE % (unsigned long long)n;
        if (limit == DRAW_RANGE) {
            continue;
        }
        int rejected[longest_script];
        size_t rejected_count = 0;
        for (unsigned long long value = limit; value <= (unsigned long long)RAND_MAX; value++) {
            rejected[rejected_count++] = (int)value;
        }
        rejected[rejected_count] = 4;
        play(rejected, rejected_count + 1);
        CHECK(morfo_random_int(n) == 4 % n);
        CHECK(script_at == rejected_count + 1);
        CHECK(!ran_out);
    }
}

static void test_one_draw_when_there_is_nothing_to_reject() {
    PLAY(RAND_MAX);
    CHECK(morfo_random_int((long long)DRAW_RANGE) == (long long)RAND_MAX);
    CHECK(script_at == 1);

    PLAY(5);
    CHECK(morfo_random_int(1) == 0);
    CHECK(script_at == 0);
    CHECK(morfo_random_int(1L) == 0L);
    CHECK(morfo_random_int(1LL) == 0LL);
    CHECK(script_at == 0);
}

static void test_two_draws_read_as_digits() {
    const long long n = (long long)DRAW_RANGE + 1;

    /* 3 * DRAW_RANGE + 5 is 3 * (DRAW_RANGE + 1) + 2. */
    PLAY(3, 5);
    CHECK(morfo_random_int(n) == 2);
    CHECK(script_at == 2);

    /* DRAW_RANGE² mod (DRAW_RANGE + 1) is 1, so one value is above the largest
     * multiple: both digits at their maximum. */
    PLAY(RAND_MAX, RAND_MAX, 3, 5);
    CHECK(morfo_random_int(n) == 2);
    CHECK(script_at == 4);

    /* One less than that is the largest multiple's top value, and is kept. */
    PLAY(RAND_MAX, RAND_MAX - 1);
    const long long kept = morfo_random_int(n);
    CHECK(kept >= 0 && kept < n);
    CHECK(script_at == 2);
}

#if RAND_MAX == 2147483647
static void test_three_draws_reach_llong_max() {
    PLAY(0, 0, 7);
    CHECK(morfo_random_int(LLONG_MAX) == 7);
    CHECK(script_at == 3);

    /* Past RAND_MAX by a long way: the digits are worth 2^62. */
    PLAY(1, 0, 0);
    CHECK(morfo_random_int(LLONG_MAX) == 1LL << 62);

    /* 2^93 mod (2^63 - 1) is 2^30, so the top 2^30 digit triples are rejected. */
    PLAY(RAND_MAX, RAND_MAX, RAND_MAX, 0, 0, 9);
    CHECK(morfo_random_int(LLONG_MAX) == 9);
    CHECK(script_at == 6);
}
#endif

/* Reference by hand: back to front, each swap with j drawn over [0, i]. */
static void test_shuffle_is_fisher_yates_from_the_back() {
    int v[] = {1, 2, 3, 4};
    PLAY(0, 0, 0);
    morfo_shuffle(v, 4);
    const int with_every_draw_zero[] = {2, 3, 4, 1};
    CHECK_EQ_ARRAY(v, with_every_draw_zero, 4);
    CHECK(script_at == 3);
    CHECK(!ran_out);

    int w[] = {1, 2, 3, 4};
    PLAY(3, 2, 1);
    morfo_shuffle(w, 4);
    const int identity[] = {1, 2, 3, 4};
    CHECK_EQ_ARRAY(w, identity, 4);
    CHECK(script_at == 3);

    int one = 9;
    PLAY(1);
    morfo_shuffle(&one, 1);
    morfo_shuffle(&one, 0);
    CHECK(script_at == 0);
}

static void test_sample_draws() {
    const int v[] = {10, 20, 30, 40, 50};
    int out[2] = {0, 0};

    PLAY(0, 0);
    morfo_sample(v, 5, out, 2);
    const int first_two[] = {10, 20};
    CHECK_EQ_ARRAY(out, first_two, 2);
    CHECK(script_at == 2);

    /* Bounds 5, 4, 3: a draw of 0 is below the 1 still needed and takes. */
    PLAY(4, 3, 0);
    morfo_sample(v, 5, out, 1);
    CHECK(out[0] == 30);
    CHECK(script_at == 3);

    /* The last bound is 1, which needs no draw. */
    PLAY(2, 1);
    morfo_sample(v, 3, out, 1);
    CHECK(out[0] == 30);
    CHECK(script_at == 2);
    CHECK(!ran_out);

    PLAY(0);
    morfo_sample(v, 5, out, 0);
    CHECK(script_at == 0);
}

static void test_choice_draws() {
    const int v[] = {10, 20, 30};
    PLAY(2);
    CHECK(morfo_choice(v, 3) == 30);
    CHECK(script_at == 1);

    const unsigned long long limit = DRAW_RANGE - DRAW_RANGE % 3;
    if (limit != DRAW_RANGE) {
        PLAY((int)limit, 1);
        CHECK(morfo_choice(v, 3) == 20);
        CHECK(script_at == 2);
    }

    PLAY(5);
    CHECK(morfo_choice(v, 1) == 10);
    CHECK(script_at == 0);
}

int main() {
    test_rejection_above_the_largest_multiple();
    test_one_draw_when_there_is_nothing_to_reject();
    test_two_draws_read_as_digits();
#if RAND_MAX == 2147483647
    test_three_draws_reach_llong_max();
#endif
    test_shuffle_is_fisher_yates_from_the_back();
    test_sample_draws();
    test_choice_draws();
    return morfo_test_report();
}
