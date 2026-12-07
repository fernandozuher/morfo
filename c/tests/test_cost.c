/*
 * The Concern rows that state a cost, counted: predicate, comparator and key
 * calls through counting callbacks, and allocations through malloc and free
 * renamed while the library's sources are compiled into this file. Nothing
 * here measures time. The sources are included after their system headers, so
 * the rename reaches only morfo's own calls.
 */
#include <assert.h>
#include <limits.h>
#include <math.h>
#include <stdckdint.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "morfo_test.h"

static size_t allocations;
static size_t releases;
static size_t last_request;

static void *counting_malloc(size_t size) {
    allocations++;
    last_request = size;
    return malloc(size);
}

static void counting_free(void *p) {
    releases++;
    free(p);
}

#define malloc counting_malloc
#define free counting_free

#include "../MorfoLibrary/src/binary_search.c"
#include "../MorfoLibrary/src/choice.c"
#include "../MorfoLibrary/src/chunk_by.c"
#include "../MorfoLibrary/src/count.c"
#include "../MorfoLibrary/src/count_if.c"
#include "../MorfoLibrary/src/count_substring.c"
#include "../MorfoLibrary/src/counter.c"
#include "../MorfoLibrary/src/distinct.c"
#include "../MorfoLibrary/src/drop_while.c"
#include "../MorfoLibrary/src/gcd.c"
#include "../MorfoLibrary/src/is_sorted.c"
#include "../MorfoLibrary/src/largest.c"
#include "../MorfoLibrary/src/lcm.c"
#include "../MorfoLibrary/src/lower_bound.c"
#include "../MorfoLibrary/src/max.c"
#include "../MorfoLibrary/src/max_by.c"
#include "../MorfoLibrary/src/merge.c"
#include "../MorfoLibrary/src/min.c"
#include "../MorfoLibrary/src/min_by.c"
#include "../MorfoLibrary/src/minmax.c"
#include "../MorfoLibrary/src/mismatch.c"
#include "../MorfoLibrary/src/mod_pow.c"
#include "../MorfoLibrary/src/next_permutation.c"
#include "../MorfoLibrary/src/nth_element.c"
#include "../MorfoLibrary/src/nullish.c"
#include "../MorfoLibrary/src/partition.c"
#include "../MorfoLibrary/src/prev_permutation.c"
#include "../MorfoLibrary/src/random_int.c"
#include "../MorfoLibrary/src/reverse.c"
#include "../MorfoLibrary/src/rotate.c"
#include "../MorfoLibrary/src/sample.c"
#include "../MorfoLibrary/src/saturating_add.c"
#include "../MorfoLibrary/src/saturating_sub.c"
#include "../MorfoLibrary/src/search.c"
#include "../MorfoLibrary/src/shuffle.c"
#include "../MorfoLibrary/src/sign.c"
#include "../MorfoLibrary/src/smallest.c"
#include "../MorfoLibrary/src/sort.c"
#include "../MorfoLibrary/src/split_n.c"
#include "../MorfoLibrary/src/sum.c"
#include "../MorfoLibrary/src/take_while.c"
#include "../MorfoLibrary/src/transform.c"
#include "../MorfoLibrary/src/unique.c"
#include "../MorfoLibrary/src/unique_by.c"
#include "../MorfoLibrary/src/upper_bound.c"

#undef malloc
#undef free

#include "morfo/collections.h"
#include "morfo/combinatorics.h"
#include "morfo/math.h"
#include "morfo/nullish.h"
#include "morfo/search.h"
#include "morfo/strings.h"

static size_t calls;

static bool never(int x) { (void)x; calls++; return false; }
static bool always(int x) { (void)x; calls++; return true; }
static bool below_five(int x) { calls++; return x < 5; }
static bool is_even(int x) { calls++; return x % 2 == 0; }
static bool same_value(int a, int b) { calls++; return a == b; }
static int ascending(int a, int b) { calls++; return (a > b) - (a < b); }
static int identity_key(int x) { calls++; return x; }
static int doubled(int x) { calls++; return x * 2; }
static long long add(long long acc, int x) { calls++; return acc + x; }

static void fill(int *v, size_t n) {
    for (size_t i = 0; i < n; i++) {
        v[i] = (int)i;
    }
}

#define CHECK_CALLS(expected, ...) \
    do { \
        calls = 0; \
        (void)(__VA_ARGS__); \
        morfo_test_record(calls == (size_t)(expected), __FILE__, __LINE__, #__VA_ARGS__); \
    } while (0)

/* Each row is checked at n and at 2n, as the plan's "growth when the input
 * doubles": a count that is exactly n at both sizes cannot be a hidden loop. */
static void test_predicate_calls() {
    enum { sizes = 3 };
    const size_t lengths[sizes] = {8, 512, 1024};
    int v[1024];

    for (size_t s = 0; s < sizes; s++) {
        const size_t n = lengths[s];
        fill(v, n);

        /* Concern "the predicate", "cost": each element once. */
        CHECK_CALLS(n, morfo_count_if(v, n, never));

        /* Concern "the predicate" of take_while: up to and including the first failure. */
        CHECK_CALLS(6, morfo_take_while(v, n >= 6 ? n : 6, below_five));
        CHECK_CALLS(6, morfo_drop_while(v, n >= 6 ? n : 6, below_five));
        CHECK_CALLS(n, morfo_take_while(v, n, always));
        CHECK_CALLS(n, morfo_drop_while(v, n, always));
        CHECK_CALLS(1, morfo_take_while(v, n, never));
        CHECK_CALLS(1, morfo_drop_while(v, n, never));
        CHECK_CALLS(0, morfo_take_while(v, 0, always));

        CHECK_CALLS(n, morfo_transform(v, n, doubled));

        fill(v, n);
        CHECK_CALLS(n, morfo_partition(v, n, is_even));

        fill(v, n);
        size_t starts[1024];
        CHECK_CALLS(n - 1, morfo_chunk_by(v, n, same_value, starts));
        CHECK_CALLS(0, morfo_chunk_by(v, 1, same_value, starts));
        CHECK_CALLS(0, morfo_chunk_by(v, 0, same_value, starts));

        CHECK_CALLS(n, morfo_unique_by(v, n, identity_key));
        CHECK_CALLS(0, morfo_unique_by(v, 0, identity_key));
        fill(v, n);

        CHECK_CALLS(n - 1, morfo_max_by(v, n, ascending));
        CHECK_CALLS(n - 1, morfo_min_by(v, n, ascending));
        CHECK_CALLS(0, morfo_max_by(v, 1, ascending));

        CHECK_CALLS(n - 1, morfo_is_sorted_by(v, n, ascending));
        int reversed = v[1];
        v[1] = v[0] - 1;
        CHECK_CALLS(1, morfo_is_sorted_by(v, n, ascending));
        v[1] = reversed;

        long long s1 = 0, s2 = 0, s3 = 0;
        calls = 0;
        morfo_reduce_many(v, n, add, &s1, add, &s2, add, &s3);
        CHECK(calls == 3 * n);
        CHECK(s1 == (long long)(n * (n - 1) / 2) && s2 == s1 && s3 == s1);
    }
}

#define CHECK_NO_ALLOCATION(...) \
    do { \
        const size_t before = allocations; \
        __VA_ARGS__; \
        morfo_test_record(allocations == before, __FILE__, __LINE__, "allocates nothing: " #__VA_ARGS__); \
    } while (0)

/* Concern rows promising "no allocation" and O(1) space, for every function
 * that makes the promise, and for the others that have no reason to allocate. */
static void test_no_allocation() {
    enum { n = 64 };
    int v[n], w[n], out[n];
    size_t starts[n];
    double d[n];
    fill(v, n);
    fill(w, n);
    for (size_t i = 0; i < n; i++) {
        d[i] = (double)i / 3.0;
    }
    char text[] = "the cat sat on the mat";
    char *parts[8];

    CHECK_NO_ALLOCATION(morfo_count(v, n, 3));
    CHECK_NO_ALLOCATION(morfo_count_if(v, n, is_even));
    CHECK_NO_ALLOCATION(morfo_is_sorted(v, n));
    CHECK_NO_ALLOCATION(morfo_transform(w, n, doubled));
    CHECK_NO_ALLOCATION((void)morfo_partition(w, n, is_even));
    CHECK_NO_ALLOCATION(morfo_take_while(v, n, always));
    CHECK_NO_ALLOCATION(morfo_drop_while(v, n, always));
    CHECK_NO_ALLOCATION(morfo_rotate(w, n, 7));
    CHECK_NO_ALLOCATION(morfo_chunk_by(v, n, same_value, starts));
    CHECK_NO_ALLOCATION((void)morfo_unique(w, n));
    CHECK_NO_ALLOCATION((void)morfo_unique_by(w, n, identity_key));
    CHECK_NO_ALLOCATION(morfo_shuffle(w, n));
    CHECK_NO_ALLOCATION(morfo_sample(v, n, out, 8));
    CHECK_NO_ALLOCATION(morfo_choice(v, n));
    CHECK_NO_ALLOCATION(morfo_merge(v, 16, v + 16, 16, out));
    CHECK_NO_ALLOCATION(morfo_nth_element(w, n, 9));
    CHECK_NO_ALLOCATION(morfo_sort(w, n));
    CHECK_NO_ALLOCATION(morfo_next_permutation(w, n));
    CHECK_NO_ALLOCATION(morfo_prev_permutation(w, n));
    CHECK_NO_ALLOCATION(morfo_sum(v, n));
    /* Concern "space" of sum: partials in a fixed array on the stack. */
    CHECK_NO_ALLOCATION(morfo_sum(d, n));
    CHECK_NO_ALLOCATION(morfo_max(v, n));
    CHECK_NO_ALLOCATION(morfo_min(v, n));
    CHECK_NO_ALLOCATION(morfo_minmax(v, n));
    CHECK_NO_ALLOCATION(morfo_max_by(v, n, ascending));
    CHECK_NO_ALLOCATION(morfo_min_by(v, n, ascending));
    CHECK_NO_ALLOCATION(morfo_gcd(v, n));
    CHECK_NO_ALLOCATION(morfo_lcm(v, 4));
    CHECK_NO_ALLOCATION(morfo_mod_pow(3, 200, 1000000007));
    CHECK_NO_ALLOCATION(morfo_random_int(100));
    CHECK_NO_ALLOCATION(morfo_lower_bound(v, n, 10));
    CHECK_NO_ALLOCATION(morfo_upper_bound(v, n, 10));
    CHECK_NO_ALLOCATION(morfo_binary_search(v, n, 10));
    CHECK_NO_ALLOCATION(morfo_search(v, n, v + 5, 3));
    CHECK_NO_ALLOCATION(morfo_mismatch(v, n, w, n));
    CHECK_NO_ALLOCATION(morfo_count_substring(text, "at"));
    CHECK_NO_ALLOCATION(morfo_reverse(text));
    CHECK_NO_ALLOCATION(morfo_split_n(text, " ", 8, parts));
    CHECK_NO_ALLOCATION(morfo_or_if_nullptr((void *[]){nullptr, v}, 2));
    /* smallest and largest with k >= n: "the copy is `out` itself". */
    CHECK_NO_ALLOCATION(morfo_smallest(v, n, n, out));
    CHECK_NO_ALLOCATION(morfo_largest(v, n, n, out));
    CHECK_NO_ALLOCATION(morfo_smallest(v, n, 0, out));
    CHECK_NO_ALLOCATION(morfo_largest(v, n, 0, out));
    CHECK_NO_ALLOCATION(morfo_at(v, n, -1) = 0);
    fill(v, n);
}

/* Concern "cost" of distinct: one allocation of `n` indices, freed before it returns. */
static void test_allocating_functions() {
    int v[] = {1, 2, 1, 3, 2, 1};
    allocations = releases = 0;
    size_t kept = morfo_distinct(v, 6);
    CHECK(kept == 3);
    CHECK(allocations == 1 && releases == 1);
    CHECK(last_request == 6 * sizeof(size_t));

    int population[] = {5, 1, 4, 2, 3};
    int out[5];
    allocations = releases = 0;
    last_request = 0;
    CHECK(morfo_smallest(population, 5, 2, out) == 2);
    CHECK(allocations == 1 && releases == 1);
    CHECK(last_request == 5 * sizeof(int));

    allocations = releases = 0;
    last_request = 0;
    CHECK(morfo_largest(population, 5, 2, out) == 2);
    CHECK(allocations == 1 && releases == 1);
    CHECK(last_request == 5 * sizeof(int));

    /* Two allocations, of which one is freed before return, per the header. */
    const int values[] = {3, 1, 3};
    size_t len;
    allocations = releases = 0;
    morfo_counter_entry_int *entries = morfo_counter(values, 3, &len);
    CHECK(allocations == 2 && releases == 1);
    CHECK(last_request == len * sizeof *entries);
    free(entries);

    allocations = releases = 0;
    CHECK(morfo_counter(values, 0, &len) == nullptr);
    CHECK(allocations == 0 && releases == 0);
}

int main() {
    test_predicate_calls();
    test_no_allocation();
    test_allocating_functions();
    return morfo_test_report();
}
