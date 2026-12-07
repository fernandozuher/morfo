#ifndef MORFO_MIN_H
#define MORFO_MIN_H

#include <stddef.h>

/*
 * Returns the smallest of the first `n` values in `v`. `n` must be greater
 * than 0 — an empty array has no minimum, and there is no value the
 * result could take to say so; `v` is never written to.
 *
 * The result is the element type, not the widened one morfo_sum returns:
 * a minimum is always one of the inputs, so it cannot overflow.
 *
 * Comparison is C's own <, so the float forms carry its NaN semantics.
 * NaN compares smaller than nothing, itself included, so a NaN after the
 * first element is skipped, while a NaN at v[0] is returned unchallenged.
 *
 * Prefer the morfo_min(v, n) macro below over calling these directly.
 */
int morfo_min_int(const int *v, size_t n);
long morfo_min_long(const long *v, size_t n);
long long morfo_min_longlong(const long long *v, size_t n);
double morfo_min_double(const double *v, size_t n);
float morfo_min_float(const float *v, size_t n);

/*
 * Dispatches on the pointer type of `v`, which carries the element type:
 *
 *   size_t n;
 *   int *scores = morfo_readln(int, &n);
 *   int worst = morfo_min(scores, n);
 *
 * Every type is listed twice, once as `T *` and once as `const T *`, so
 * that taking the minimum of a const array compiles.
 */
#define morfo_min(v, n) \
    (_Generic((v), \
        int *: morfo_min_int, \
        const int *: morfo_min_int, \
        long *: morfo_min_long, \
        const long *: morfo_min_long, \
        long long *: morfo_min_longlong, \
        const long long *: morfo_min_longlong, \
        double *: morfo_min_double, \
        const double *: morfo_min_double, \
        float *: morfo_min_float, \
        const float *: morfo_min_float \
    )((v), (n)))

/*
 * The binary step that morfo_min_of nests. Inlined rather than compiled
 * into the library, so that the scalar form costs a comparison instead of
 * a call. Prefer the morfo_min_of(...) macro below over calling these
 * directly.
 */
static inline int morfo_min2_int(int a, int b) { return b < a ? b : a; }
static inline long morfo_min2_long(long a, long b) { return b < a ? b : a; }
static inline long long morfo_min2_longlong(long long a, long long b) { return b < a ? b : a; }
static inline double morfo_min2_double(double a, double b) { return b < a ? b : a; }
static inline float morfo_min2_float(float a, float b) { return b < a ? b : a; }

/*
 * Returns the smallest of 2 to 8 values, for the case where they are
 * separate variables rather than an array:
 *
 *   int nearest = morfo_min_of(north, south, east, west);
 *
 * Unlike the array form there is no precondition, an argument list never
 * being empty. Each argument is evaluated exactly once, which is what this
 * has over the usual ((a) < (b) ? (a) : (b)) macro.
 *
 * Every argument converts to the type of the *first* one, which is the one
 * _Generic dispatches on: morfo_min_of(2, 1.5) is 1, while
 * morfo_min_of(1.5, 2) is 1.5. Put the widest type first.
 */
#define morfo_min_of(...) \
    MORFO_MIN_OF_PICK_(__VA_ARGS__, \
        MORFO_MIN_OF_8_, MORFO_MIN_OF_7_, MORFO_MIN_OF_6_, MORFO_MIN_OF_5_, \
        MORFO_MIN_OF_4_, MORFO_MIN_OF_3_, MORFO_MIN_OF_2_)(__VA_ARGS__)

/* The arm name lands in the 9th slot only for the right argument count. */
#define MORFO_MIN_OF_PICK_(a1, a2, a3, a4, a5, a6, a7, a8, NAME, ...) NAME

/*
 * A left fold, first argument dispatching every step, because that is what
 * the array form is: each comparison keeps its running best, and only a value
 * strictly smaller replaces it. A fold from the right, or a step dispatching
 * on its own first operand, would change the answer for ties, for a NaN and
 * for arguments of different types.
 */
#define MORFO_MIN_OF_STEP_(first, best, next) \
    (_Generic((first), \
        int: morfo_min2_int, \
        long: morfo_min2_long, \
        long long: morfo_min2_longlong, \
        double: morfo_min2_double, \
        float: morfo_min2_float \
    )((best), (next)))

#define MORFO_MIN_OF_2_(a, b) MORFO_MIN_OF_STEP_(a, a, b)
#define MORFO_MIN_OF_3_(a, b, c) MORFO_MIN_OF_STEP_(a, MORFO_MIN_OF_2_(a, b), c)
#define MORFO_MIN_OF_4_(a, b, c, d) MORFO_MIN_OF_STEP_(a, MORFO_MIN_OF_3_(a, b, c), d)
#define MORFO_MIN_OF_5_(a, b, c, d, e) MORFO_MIN_OF_STEP_(a, MORFO_MIN_OF_4_(a, b, c, d), e)
#define MORFO_MIN_OF_6_(a, b, c, d, e, f) MORFO_MIN_OF_STEP_(a, MORFO_MIN_OF_5_(a, b, c, d, e), f)
#define MORFO_MIN_OF_7_(a, b, c, d, e, f, g) MORFO_MIN_OF_STEP_(a, MORFO_MIN_OF_6_(a, b, c, d, e, f), g)
#define MORFO_MIN_OF_8_(a, b, c, d, e, f, g, h) MORFO_MIN_OF_STEP_(a, MORFO_MIN_OF_7_(a, b, c, d, e, f, g), h)

#endif
