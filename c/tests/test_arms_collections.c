/*
 * Every _Generic arm of morfo/collections.h, const pointer arms included, with
 * the input left unmodified where the docs say so. morfo_at and
 * morfo_reduce_many select nothing by type and are exercised directly below.
 */
#include <limits.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>

#include "morfo_arms.h"
#include "morfo_test.h"

#include "morfo/collections.h"

#define T int
#define SUFFIX int
#include "arms_collections.inc"
#undef T
#undef SUFFIX

#define T long
#define SUFFIX long
#include "arms_collections.inc"
#undef T
#undef SUFFIX

#define T long long
#define SUFFIX longlong
#include "arms_collections.inc"
#undef T
#undef SUFFIX

#define T double
#define SUFFIX double
#include "arms_collections.inc"
#undef T
#undef SUFFIX

#define T float
#define SUFFIX float
#include "arms_collections.inc"
#undef T
#undef SUFFIX

#define T char
#define SUFFIX char
#define IS_CHAR
#include "arms_collections.inc"
#undef T
#undef SUFFIX
#undef IS_CHAR

typedef struct {
    int x;
    int y;
} point;

static int index_calls;
static ptrdiff_t next_index() {
    index_calls++;
    return -1;
}

static void test_at() {
    int values[] = {10, 20, 30};
    CHECK(morfo_at(values, 3, 0) == 10);
    CHECK(morfo_at(values, 3, 2) == 30);
    CHECK(morfo_at(values, 3, -1) == 30);
    CHECK(morfo_at(values, 3, -3) == 10);

    /* Concern "write access": the header promises an assignable lvalue. */
    morfo_at(values, 3, -1) = 99;
    CHECK(values[2] == 99);
    morfo_at(values, 3, 0)++;
    CHECK(values[0] == 11);
    CHECK(&morfo_at(values, 3, 1) == &values[1]);

    const int constant[] = {1, 2};
    CHECK(morfo_at(constant, 2, -2) == 1);
    static_assert(TYPE_IS(morfo_at(constant, 2, 0), int));

    point points[] = {{1, 2}, {3, 4}};
    CHECK(morfo_at(points, 2, -1).y == 4);
    morfo_at(points, 2, 0).x = 7;
    CHECK(points[0].x == 7);

    double reals[] = {0.5, 1.5};
    CHECK(morfo_at(reals, 2, -1) == 1.5);
    char *words[] = {(char[]){"a"}, (char[]){"b"}};
    CHECK(morfo_at(words, 2, -2)[0] == 'a');

    ptrdiff_t i = -2;
    size_t n = 3;
    int *cursor = values;
    CHECK(morfo_at(cursor++, n++, i++) == 20);
    CHECK(cursor == values + 1 && n == 4 && i == -1);

    index_calls = 0;
    CHECK(morfo_at(values, 3, next_index()) == 99);
    CHECK(index_calls == 1);

    long as_long = -2;
    CHECK(morfo_at(values, 3, as_long) == 20);
}

static long long add(long long acc, int x) { return acc + x; }
static double add_halves(double acc, int x) { return acc + x / 2.0; }
static int tally(int acc, int x) { (void)x; return acc + 1; }
static int larger(int acc, int x) { return x > acc ? x : acc; }
static int smaller(int acc, int x) { return x < acc ? x : acc; }
static long product(long acc, int x) { return acc * x; }
static float last(float acc, int x) { (void)acc; return (float)x; }
static unsigned xor_all(unsigned acc, int x) { return acc ^ (unsigned)x; }

static const int fold_input[] = {1, 2, 3, 4};

static void test_reduce_many_arities() {
    long long s;
    double h;
    int t, big, low;
    long p;
    float f;
    unsigned x;

#define RESET() (s = 0, h = 0.0, t = 0, big = INT_MIN, low = INT_MAX, p = 1, f = 0.0f, x = 0u)

    RESET();
    morfo_reduce_many(fold_input, 4, add, &s, add_halves, &h);
    CHECK(s == 10 && h == 5.0);

    RESET();
    morfo_reduce_many(fold_input, 4, add, &s, add_halves, &h, tally, &t);
    CHECK(s == 10 && h == 5.0 && t == 4);

    RESET();
    morfo_reduce_many(fold_input, 4, add, &s, add_halves, &h, tally, &t, larger, &big);
    CHECK(s == 10 && h == 5.0 && t == 4 && big == 4);

    RESET();
    morfo_reduce_many(fold_input, 4, add, &s, add_halves, &h, tally, &t, larger, &big, smaller, &low);
    CHECK(s == 10 && h == 5.0 && t == 4 && big == 4 && low == 1);

    RESET();
    morfo_reduce_many(fold_input, 4, add, &s, add_halves, &h, tally, &t, larger, &big, smaller, &low,
                      product, &p);
    CHECK(s == 10 && h == 5.0 && t == 4 && big == 4 && low == 1 && p == 24);

    RESET();
    morfo_reduce_many(fold_input, 4, add, &s, add_halves, &h, tally, &t, larger, &big, smaller, &low,
                      product, &p, last, &f);
    CHECK(s == 10 && h == 5.0 && t == 4 && big == 4 && low == 1 && p == 24 && f == 4.0f);

    RESET();
    morfo_reduce_many(fold_input, 4, add, &s, add_halves, &h, tally, &t, larger, &big, smaller, &low,
                      product, &p, last, &f, xor_all, &x);
    CHECK(s == 10 && h == 5.0 && t == 4 && big == 4 && low == 1 && p == 24 && f == 4.0f && x == 4u);

    /* Empty input returns the seeds unchanged, each accumulator its own type. */
    s = 41;
    h = 2.5;
    morfo_reduce_many(fold_input, 0, add, &s, add_halves, &h);
    CHECK(s == 41 && h == 2.5);
#undef RESET
}

static int trace[16];
static size_t trace_len;
static int note_first(int acc, int x) { trace[trace_len++] = 100 + x; return acc; }
static int note_second(int acc, int x) { trace[trace_len++] = 200 + x; return acc; }

static int v_evaluations;
static int n_evaluations;
static const int *next_v() { v_evaluations++; return fold_input; }
static int next_n() { n_evaluations++; return 3; }

static double add_real(double acc, double x) { return acc + x; }
static double biggest_real(double acc, double x) { return x > acc ? x : acc; }
static int add_x(int acc, point p) { return acc + p.x; }
static int add_y(int acc, point p) { return acc + p.y; }

static void test_reduce_many_contract() {
    /* Concern "evaluation order": left fold, folds in argument order per element. */
    int a = 0, b = 0;
    trace_len = 0;
    morfo_reduce_many(fold_input, 3, note_first, &a, note_second, &b);
    const int expected[] = {101, 201, 102, 202, 103, 203};
    CHECK(trace_len == 6);
    CHECK_EQ_ARRAY(trace, expected, 6);

    int sum1 = 0, sum2 = 0;
    v_evaluations = 0;
    n_evaluations = 0;
    morfo_reduce_many(next_v(), next_n(), tally, &sum1, larger, &sum2);
    CHECK(v_evaluations == 1 && n_evaluations == 1);
    CHECK(sum1 == 3 && sum2 == 3);

    int mutable_input[] = {4, 5};
    int count = 0, top = INT_MIN;
    morfo_reduce_many(mutable_input, 2, tally, &count, larger, &top);
    CHECK(count == 2 && top == 5);
    CHECK(mutable_input[0] == 4 && mutable_input[1] == 5);

    /* Concern "input" and "accumulator types": any element type, no _Generic. */
    const double reals[] = {0.5, 2.5};
    double total = 0.0, biggest = 0.0;
    morfo_reduce_many(reals, 2, add_real, &total, biggest_real, &biggest);
    CHECK(total == 3.0 && biggest == 2.5);

    const point points[] = {{1, 2}, {3, 4}};
    int xs = 0, ys = 0;
    morfo_reduce_many(points, 2, add_x, &xs, add_y, &ys);
    CHECK(xs == 4 && ys == 6);
}

int main() {
    arm_int();
    arm_long();
    arm_longlong();
    arm_double();
    arm_float();
    arm_char();
    test_at();
    test_reduce_many_arities();
    test_reduce_many_contract();
    return morfo_test_report();
}
