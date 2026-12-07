#ifndef MORFO_REDUCE_MANY_H
#define MORFO_REDUCE_MANY_H

#include <stddef.h>

/*
 * Runs every fold over the first `n` elements of `v` in one pass. Folds
 * are given as alternating operation and accumulator-pointer arguments,
 * and each result is assigned through its pointer:
 *
 *     int v[] = {1, 2, 3};
 *     long long sum = 0;
 *     int biggest = INT_MIN;
 *
 *     morfo_reduce_many(v, 3, add, &sum, larger, &biggest);
 *
 * where the operations are ordinary functions taking (accumulator,
 * element) and returning the new accumulator:
 *
 *     static long long add(long long a, int v) { return a + v; }
 *     static int larger(int a, int v) { return v > a ? v : a; }
 *
 * The accumulators keep their own types, and their seeds are just their
 * initialisers. Between 2 and 8 pairs. `v` and `n` are each evaluated
 * once, so expressions with side effects are safe; `v` is never written
 * to. Unlike every other port, the results come back through pointers
 * rather than as the expression's value — C has no tuple to return.
 * See docs/modules/collections.md.
 */
#define morfo_reduce_many(v, n, ...) \
    MORFO_REDUCE_MANY_PICK_(__VA_ARGS__, \
        MORFO_REDUCE_MANY_8_, MORFO_REDUCE_MANY_8_, \
        MORFO_REDUCE_MANY_7_, MORFO_REDUCE_MANY_7_, \
        MORFO_REDUCE_MANY_6_, MORFO_REDUCE_MANY_6_, \
        MORFO_REDUCE_MANY_5_, MORFO_REDUCE_MANY_5_, \
        MORFO_REDUCE_MANY_4_, MORFO_REDUCE_MANY_4_, \
        MORFO_REDUCE_MANY_3_, MORFO_REDUCE_MANY_3_, \
        MORFO_REDUCE_MANY_2_)((v), (n), __VA_ARGS__)

/* N pairs arrive as 2N arguments, so the arm name lands in the 17th slot
 * only for the right N — hence the doubled padding above. */
#define MORFO_REDUCE_MANY_PICK_( \
    o1, a1, o2, a2, o3, a3, o4, a4, o5, a5, o6, a6, o7, a7, o8, a8, NAME, ...) NAME

#define MORFO_REDUCE_MANY_2_(v, n, o1, a1, o2, a2) \
    do { \
        auto morfo_reduce_many_v_ = (v); \
        const size_t morfo_reduce_many_n_ = (size_t)(n); \
        for (size_t morfo_reduce_many_i_ = 0; \
             morfo_reduce_many_i_ < morfo_reduce_many_n_; \
             ++morfo_reduce_many_i_) { \
            *(a1) = o1(*(a1), morfo_reduce_many_v_[morfo_reduce_many_i_]); \
            *(a2) = o2(*(a2), morfo_reduce_many_v_[morfo_reduce_many_i_]); \
        } \
    } while (0)

#define MORFO_REDUCE_MANY_3_(v, n, o1, a1, o2, a2, o3, a3) \
    do { \
        auto morfo_reduce_many_v_ = (v); \
        const size_t morfo_reduce_many_n_ = (size_t)(n); \
        for (size_t morfo_reduce_many_i_ = 0; \
             morfo_reduce_many_i_ < morfo_reduce_many_n_; \
             ++morfo_reduce_many_i_) { \
            *(a1) = o1(*(a1), morfo_reduce_many_v_[morfo_reduce_many_i_]); \
            *(a2) = o2(*(a2), morfo_reduce_many_v_[morfo_reduce_many_i_]); \
            *(a3) = o3(*(a3), morfo_reduce_many_v_[morfo_reduce_many_i_]); \
        } \
    } while (0)

#define MORFO_REDUCE_MANY_4_(v, n, o1, a1, o2, a2, o3, a3, o4, a4) \
    do { \
        auto morfo_reduce_many_v_ = (v); \
        const size_t morfo_reduce_many_n_ = (size_t)(n); \
        for (size_t morfo_reduce_many_i_ = 0; \
             morfo_reduce_many_i_ < morfo_reduce_many_n_; \
             ++morfo_reduce_many_i_) { \
            *(a1) = o1(*(a1), morfo_reduce_many_v_[morfo_reduce_many_i_]); \
            *(a2) = o2(*(a2), morfo_reduce_many_v_[morfo_reduce_many_i_]); \
            *(a3) = o3(*(a3), morfo_reduce_many_v_[morfo_reduce_many_i_]); \
            *(a4) = o4(*(a4), morfo_reduce_many_v_[morfo_reduce_many_i_]); \
        } \
    } while (0)

#define MORFO_REDUCE_MANY_5_(v, n, o1, a1, o2, a2, o3, a3, o4, a4, o5, a5) \
    do { \
        auto morfo_reduce_many_v_ = (v); \
        const size_t morfo_reduce_many_n_ = (size_t)(n); \
        for (size_t morfo_reduce_many_i_ = 0; \
             morfo_reduce_many_i_ < morfo_reduce_many_n_; \
             ++morfo_reduce_many_i_) { \
            *(a1) = o1(*(a1), morfo_reduce_many_v_[morfo_reduce_many_i_]); \
            *(a2) = o2(*(a2), morfo_reduce_many_v_[morfo_reduce_many_i_]); \
            *(a3) = o3(*(a3), morfo_reduce_many_v_[morfo_reduce_many_i_]); \
            *(a4) = o4(*(a4), morfo_reduce_many_v_[morfo_reduce_many_i_]); \
            *(a5) = o5(*(a5), morfo_reduce_many_v_[morfo_reduce_many_i_]); \
        } \
    } while (0)

#define MORFO_REDUCE_MANY_6_(v, n, o1, a1, o2, a2, o3, a3, o4, a4, o5, a5, o6, a6) \
    do { \
        auto morfo_reduce_many_v_ = (v); \
        const size_t morfo_reduce_many_n_ = (size_t)(n); \
        for (size_t morfo_reduce_many_i_ = 0; \
             morfo_reduce_many_i_ < morfo_reduce_many_n_; \
             ++morfo_reduce_many_i_) { \
            *(a1) = o1(*(a1), morfo_reduce_many_v_[morfo_reduce_many_i_]); \
            *(a2) = o2(*(a2), morfo_reduce_many_v_[morfo_reduce_many_i_]); \
            *(a3) = o3(*(a3), morfo_reduce_many_v_[morfo_reduce_many_i_]); \
            *(a4) = o4(*(a4), morfo_reduce_many_v_[morfo_reduce_many_i_]); \
            *(a5) = o5(*(a5), morfo_reduce_many_v_[morfo_reduce_many_i_]); \
            *(a6) = o6(*(a6), morfo_reduce_many_v_[morfo_reduce_many_i_]); \
        } \
    } while (0)

#define MORFO_REDUCE_MANY_7_(v, n, o1, a1, o2, a2, o3, a3, o4, a4, o5, a5, o6, a6, o7, a7) \
    do { \
        auto morfo_reduce_many_v_ = (v); \
        const size_t morfo_reduce_many_n_ = (size_t)(n); \
        for (size_t morfo_reduce_many_i_ = 0; \
             morfo_reduce_many_i_ < morfo_reduce_many_n_; \
             ++morfo_reduce_many_i_) { \
            *(a1) = o1(*(a1), morfo_reduce_many_v_[morfo_reduce_many_i_]); \
            *(a2) = o2(*(a2), morfo_reduce_many_v_[morfo_reduce_many_i_]); \
            *(a3) = o3(*(a3), morfo_reduce_many_v_[morfo_reduce_many_i_]); \
            *(a4) = o4(*(a4), morfo_reduce_many_v_[morfo_reduce_many_i_]); \
            *(a5) = o5(*(a5), morfo_reduce_many_v_[morfo_reduce_many_i_]); \
            *(a6) = o6(*(a6), morfo_reduce_many_v_[morfo_reduce_many_i_]); \
            *(a7) = o7(*(a7), morfo_reduce_many_v_[morfo_reduce_many_i_]); \
        } \
    } while (0)

#define MORFO_REDUCE_MANY_8_(v, n, o1, a1, o2, a2, o3, a3, o4, a4, o5, a5, o6, a6, o7, a7, o8, a8) \
    do { \
        auto morfo_reduce_many_v_ = (v); \
        const size_t morfo_reduce_many_n_ = (size_t)(n); \
        for (size_t morfo_reduce_many_i_ = 0; \
             morfo_reduce_many_i_ < morfo_reduce_many_n_; \
             ++morfo_reduce_many_i_) { \
            *(a1) = o1(*(a1), morfo_reduce_many_v_[morfo_reduce_many_i_]); \
            *(a2) = o2(*(a2), morfo_reduce_many_v_[morfo_reduce_many_i_]); \
            *(a3) = o3(*(a3), morfo_reduce_many_v_[morfo_reduce_many_i_]); \
            *(a4) = o4(*(a4), morfo_reduce_many_v_[morfo_reduce_many_i_]); \
            *(a5) = o5(*(a5), morfo_reduce_many_v_[morfo_reduce_many_i_]); \
            *(a6) = o6(*(a6), morfo_reduce_many_v_[morfo_reduce_many_i_]); \
            *(a7) = o7(*(a7), morfo_reduce_many_v_[morfo_reduce_many_i_]); \
            *(a8) = o8(*(a8), morfo_reduce_many_v_[morfo_reduce_many_i_]); \
        } \
    } while (0)

#endif
