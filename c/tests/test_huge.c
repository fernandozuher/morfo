/*
 * Enormous counts: the sizes the docs say have an answer. The `size` paths of
 * morfo_read_n_alloc end the process on purpose, so they run in a child; the
 * reads never start, the allocation failing first, so no input is needed.
 */
#include <stdint.h>
#include <stdlib.h>

#include "morfo_child.h"
#include "morfo_test.h"

#include "morfo/collections.h"
#include "morfo/read.h"
#include "morfo/search.h"
#include "morfo/skip_input.h"

/* Under ASan an impossible malloc is a report and an abort by default, which
 * would hide the library's own message. */
const char *__asan_default_options() {
    return "allocator_may_return_null=1";
}

static void alloc_int() { (void)morfo_read_n_alloc(int, SIZE_MAX); }
static void alloc_long() { (void)morfo_read_n_alloc(long, SIZE_MAX); }
static void alloc_longlong() { (void)morfo_read_n_alloc(long long, SIZE_MAX); }
static void alloc_double() { (void)morfo_read_n_alloc(double, SIZE_MAX); }
static void alloc_float() { (void)morfo_read_n_alloc(float, SIZE_MAX); }

/* What a negative `int n` becomes, the case the alloc.h comment names. */
static void alloc_negative_count() {
    int n = -1;
    (void)morfo_read_n_alloc(int, (size_t)n);
}

static void alloc_absurd_but_representable() {
    (void)morfo_read_n_alloc(int, SIZE_MAX / sizeof(int) / 2);
}

static void skip_more_than_there_is() {
    morfo_skip_input_n(SIZE_MAX);
}

static void expect_exit_failure(void (*body)(), const char *message) {
    const morfo_child_outcome outcome = morfo_child_run(body);
    CHECK(outcome.exited);
    CHECK(outcome.exit_status == EXIT_FAILURE);
    CHECK(strstr(outcome.stderr_text, message) != nullptr);
}

static void test_unrepresentable_sizes() {
    expect_exit_failure(alloc_int, "not representable");
    expect_exit_failure(alloc_long, "not representable");
    expect_exit_failure(alloc_longlong, "not representable");
    expect_exit_failure(alloc_double, "not representable");
    expect_exit_failure(alloc_float, "not representable");
    expect_exit_failure(alloc_negative_count, "not representable");
    expect_exit_failure(alloc_absurd_but_representable, "out of memory");
}

static void test_skip_ends_at_the_input() {
    expect_exit_failure(skip_more_than_there_is, "end of input");
}

/* Enormous counts that the contract answers without reading that far. */
static void test_counts_answered_without_reading_them() {
    const int v[] = {3, 1, 2};
    int out[3];

    /* "`k` or `n` when `k` is larger". */
    CHECK(morfo_smallest(v, 3, SIZE_MAX, out) == 3);
    CHECK(out[0] == 1 && out[2] == 3);
    CHECK(morfo_largest(v, 3, SIZE_MAX, out) == 3);
    CHECK(out[0] == 3 && out[2] == 1);

    /* "the result is always an index into both, in [0, min(n, m)]". */
    CHECK(morfo_mismatch(v, 3, v, SIZE_MAX) == 3);
    CHECK(morfo_mismatch(v, SIZE_MAX, v, 3) == 3);

    /* "a `sub` longer than `v` is never found", answered before reading it. */
    CHECK(morfo_search(v, 3, v, SIZE_MAX) == 3);
    CHECK(morfo_search(v, 0, v, SIZE_MAX) == 0);
}

int main() {
    test_unrepresentable_sizes();
    test_skip_ends_at_the_input();
    test_counts_answered_without_reading_them();
    return morfo_test_report();
}
