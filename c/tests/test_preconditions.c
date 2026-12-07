/*
 * The preconditions the docs say are asserted, each violated in a child. In an
 * NDEBUG build they are undefined and this file checks nothing: no other test
 * in the suite relies on an assert firing.
 */
#include <signal.h>

#include "morfo_child.h"
#include "morfo_test.h"

#include "morfo/at.h"
#include "morfo/choice.h"
#include "morfo/max.h"
#include "morfo/min.h"
#include "morfo/minmax.h"
#include "morfo/mod_pow.h"
#include "morfo/nth_element.h"
#include "morfo/random_int.h"
#include "morfo/sample.h"
#include "morfo/split_n.h"

#ifndef NDEBUG
static int sink;
static int values[] = {1, 2, 3};

static void at_past_the_end() { sink = morfo_at(values, 3, 3); }
static void at_before_the_start() { sink = morfo_at(values, 3, -4); }
static void at_on_empty() { sink = morfo_at(values, 0, -1); }
static void choice_of_nothing() { sink = morfo_choice(values, 0); }
static void max_of_nothing() { sink = morfo_max(values, 0); }
static void min_of_nothing() { sink = morfo_min(values, 0); }
static void minmax_of_nothing() { sink = morfo_minmax(values, 0).min; }
static void sample_too_many() { int out[4]; morfo_sample(values, 3, out, 4); }
static void nth_out_of_range() { sink = morfo_nth_element(values, 3, 3); }
static void mod_pow_zero_mod() { sink = morfo_mod_pow(2, 2, 0); }
static void mod_pow_negative_mod() { sink = morfo_mod_pow(2, 2, -3); }
static void mod_pow_negative_exp() { sink = morfo_mod_pow(2, -1, 5); }
static void random_int_zero() { sink = morfo_random_int(0); }
static void random_int_negative() { sink = morfo_random_int(-5); }
static void split_empty_separator() { char s[] = "ab"; char *parts[2]; morfo_split_n(s, "", 2, parts); }
static void split_zero_pieces() { char s[] = "ab"; char *parts[1]; morfo_split_n(s, ",", 0, parts); }

static void expect_abort(void (*body)()) {
    const morfo_child_outcome outcome = morfo_child_run(body);
    CHECK(outcome.signalled && outcome.signal_number == SIGABRT);
}
#endif

int main() {
#ifndef NDEBUG
    expect_abort(at_past_the_end);
    expect_abort(at_before_the_start);
    expect_abort(at_on_empty);
    expect_abort(choice_of_nothing);
    expect_abort(max_of_nothing);
    expect_abort(min_of_nothing);
    expect_abort(minmax_of_nothing);
    expect_abort(sample_too_many);
    expect_abort(nth_out_of_range);
    expect_abort(mod_pow_zero_mod);
    expect_abort(mod_pow_negative_mod);
    expect_abort(mod_pow_negative_exp);
    expect_abort(random_int_zero);
    expect_abort(random_int_negative);
    expect_abort(split_empty_separator);
    expect_abort(split_zero_pieces);
#endif
    return morfo_test_report();
}
