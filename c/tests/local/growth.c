/*
 * The cost rows that have no callback to count: time per input size as the
 * input doubles, for each operation, against the growth its docs promise.
 * Wall clock, so kept out of ctest; it is printed by hand and read by hand.
 *
 * Build it by hand, library sources included, at -O2 (growth.py does).
 */
#define _DARWIN_C_SOURCE
#define _GNU_SOURCE

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "morfo/collections.h"
#include "morfo/combinatorics.h"
#include "morfo/math.h"
#include "morfo/search.h"
#include "morfo/strings.h"

enum { lowest = 1 << 14, highest = 1 << 21 };

typedef void (*operation)(int *v, int *out, size_t n);

static int *volatile sink_int;
static double sink_double;

static double seconds() {
    struct timespec now;
    clock_gettime(CLOCK_PROCESS_CPUTIME_ID, &now);
    return (double)now.tv_sec + (double)now.tv_nsec * 1e-9;
}

static void fill_sorted(int *v, size_t n) {
    for (size_t i = 0; i < n; i++) {
        v[i] = (int)i;
    }
}

static void fill_random(int *v, size_t n) {
    srand(1234u);
    for (size_t i = 0; i < n; i++) {
        v[i] = rand();
    }
}

static void fill_organ_pipe(int *v, size_t n) {
    for (size_t i = 0; i < n; i++) {
        v[i] = i < n / 2 ? (int)i : (int)(n - i);
    }
}

static void fill_killer(int *v, size_t n) {
    /* Musser's median-of-three killer: the fall-back is what makes this n log n. */
    const size_t k = n / 2;
    for (size_t i = 0; i < n; i++) {
        v[i] = 0;
    }
    for (size_t i = 0; i < k; i++) {
        if (i % 2 == 1) {
            v[i] = (int)(i + 2);
        } else {
            v[i] = (int)(i + 1 + k - (k % 2 == 0 ? 0 : 1));
        }
    }
    for (size_t i = k; i < n; i++) {
        v[i] = (int)((i - k + 1) * 2);
    }
}

static void op_is_sorted(int *v, int *out, size_t n) { (void)out; sink_double += morfo_is_sorted(v, n); }
static void op_max(int *v, int *out, size_t n) { (void)out; sink_double += morfo_max(v, n); }
static void op_min(int *v, int *out, size_t n) { (void)out; sink_double += morfo_min(v, n); }
static void op_minmax(int *v, int *out, size_t n) { (void)out; sink_double += morfo_minmax(v, n).min; }
static void op_sum(int *v, int *out, size_t n) { (void)out; sink_double += (double)morfo_sum(v, n); }
static void op_mismatch(int *v, int *out, size_t n) { memcpy(out, v, n * sizeof *v); sink_double += (double)morfo_mismatch(v, n, out, n); }
static void op_merge(int *v, int *out, size_t n) { sink_double += (double)morfo_merge(v, n / 2, v + n / 2, n - n / 2, out); }
static void op_nth(int *v, int *out, size_t n) { memcpy(out, v, n * sizeof *v); sink_double += morfo_nth_element(out, n, n / 2); }
static void op_smallest(int *v, int *out, size_t n) { sink_double += (double)morfo_smallest(v, n, 16, out); }
static void op_largest(int *v, int *out, size_t n) { sink_double += (double)morfo_largest(v, n, 16, out); }
static void op_rotate(int *v, int *out, size_t n) { (void)out; morfo_rotate(v, n, 13); }
static void op_distinct(int *v, int *out, size_t n) { memcpy(out, v, n * sizeof *v); sink_double += (double)morfo_distinct(out, n); }
static void op_sort(int *v, int *out, size_t n) { memcpy(out, v, n * sizeof *v); morfo_sort(out, n); }
static void op_search_worst(int *v, int *out, size_t n) {
    /* A worst case: a period-two array against a mismatch at the last of 8. */
    for (size_t i = 0; i < n; i++) {
        out[i] = 1;
    }
    v = out;
    int pattern[8] = {1, 1, 1, 1, 1, 1, 1, 2};
    sink_double += (double)morfo_search(v, n, pattern, 8);
}

static char *text_a(size_t n) {
    char *s = malloc(n + 1);
    memset(s, 'a', n);
    s[n] = '\0';
    return s;
}

static void op_count_substring(int *v, int *out, size_t n) {
    (void)v, (void)out;
    char *s = text_a(n);
    sink_double += (double)morfo_count_substring(s, "ab");
    free(s);
}

static void op_reverse(int *v, int *out, size_t n) {
    (void)v, (void)out;
    char *s = text_a(n);
    morfo_reverse(s);
    free(s);
}

static void op_split(int *v, int *out, size_t n) {
    (void)v, (void)out;
    char *s = text_a(n);
    for (size_t i = 2; i < n; i += 2) {
        s[i] = ',';
    }
    char **parts = malloc(n * sizeof *parts);
    sink_double += (double)morfo_split_n(s, ",", n, parts);
    free(parts);
    free(s);
}

typedef struct {
    const char *name;
    void (*prepare)(int *v, size_t n);
    operation run;
    double worst_ratio;
} row;

static const row rows[] = {
    {"is_sorted", fill_sorted, op_is_sorted, 2.7},
    {"max", fill_random, op_max, 2.7},
    {"min", fill_random, op_min, 2.7},
    {"minmax", fill_random, op_minmax, 2.7},
    {"sum", fill_random, op_sum, 2.7},
    {"merge", fill_sorted, op_merge, 2.7},
    {"mismatch", fill_random, op_mismatch, 2.7},
    {"search, worst case", fill_random, op_search_worst, 2.7},
    {"rotate", fill_random, op_rotate, 2.7},
    {"reverse", fill_sorted, op_reverse, 2.7},
    {"count_substring", fill_sorted, op_count_substring, 2.7},
    {"split_n", fill_sorted, op_split, 2.7},
    {"nth_element, random", fill_random, op_nth, 2.7},
    {"nth_element, organ pipe", fill_organ_pipe, op_nth, 2.9},
    {"nth_element, median-3 killer", fill_killer, op_nth, 3.2},
    {"smallest, k=16", fill_random, op_smallest, 2.7},
    {"largest, k=16", fill_random, op_largest, 2.7},
    {"distinct", fill_random, op_distinct, 3.2},
    {"sort", fill_random, op_sort, 3.2},
};

static double time_of(const row *r, int *v, int *out, size_t n) {
    double best = 1e30;
    for (int attempt = 0; attempt < 7; attempt++) {
        r->prepare(v, n);
        size_t reps = highest / n + 1;
        const double start = seconds();
        for (size_t i = 0; i < reps; i++) {
            r->run(v, out, n);
        }
        const double each = (seconds() - start) / (double)reps;
        best = each < best ? each : best;
    }
    return best;
}

static int compare_doubles(const void *a, const void *b) {
    const double x = *(const double *)a, y = *(const double *)b;
    return (x > y) - (x < y);
}

int main() {
    int *v = malloc(highest * sizeof *v);
    int *out = malloc(highest * sizeof *out);
    sink_int = v;
    int failures = 0;
    printf("%-30s %12s %8s\n", "operation", "ratio at top", "bound");
    for (size_t i = 0; i < sizeof rows / sizeof rows[0]; i++) {
        double ratios[16];
        int count = 0;
        double previous = time_of(&rows[i], v, out, lowest);
        for (size_t n = (size_t)lowest * 2; n <= (size_t)highest; n *= 2) {
            const double now = time_of(&rows[i], v, out, n);
            ratios[count++] = previous > 0 ? now / previous : 0;
            previous = now;
        }
        qsort(ratios, (size_t)count, sizeof ratios[0], compare_doubles);
        const double median = ratios[count / 2];
        const bool ok = median <= rows[i].worst_ratio;
        failures += !ok;
        printf("%-30s %12.2f %8.2f %s\n", rows[i].name, median, rows[i].worst_ratio, ok ? "" : "ABOVE BOUND");
    }
    /* Amortized O(1) swaps per call: the cost of a walk per permutation, as n grows. */
    for (size_t k = 9; k <= 11; k++) {
        int walk[11];
        fill_sorted(walk, k);
        const double start = seconds();
        unsigned long long steps = 1;
        while (morfo_next_permutation(walk, k)) {
            steps++;
        }
        printf("next_permutation over %2zu: %.1f ns per call (%llu calls)\n", k,
               (seconds() - start) / (double)steps * 1e9, steps);
    }
    free(v);
    free(out);
    return failures ? 1 : 0;
}
