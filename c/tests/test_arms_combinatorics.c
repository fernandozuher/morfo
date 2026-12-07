/* Every _Generic arm of morfo/combinatorics.h, walked against the expected order. */
#include "morfo_arms.h"
#include "morfo_test.h"

#include "morfo/combinatorics.h"

#define ARM(SUFFIX, T) \
    static void arm_##SUFFIX() { \
        static_assert(TYPE_IS(morfo_next_permutation((T *)nullptr, 0), bool)); \
        static_assert(TYPE_IS(morfo_prev_permutation((T *)nullptr, 0), bool)); \
        T walk[] = {1, 2, 3}; \
        const T forward[6][3] = {{1, 2, 3}, {1, 3, 2}, {2, 1, 3}, {2, 3, 1}, {3, 1, 2}, {3, 2, 1}}; \
        for (int step = 0; step < 6; step++) { \
            CHECK_EQ_ARRAY(walk, forward[step], 3); \
            bool more = morfo_next_permutation(walk, 3); \
            CHECK(more == (step < 5)); \
        } \
        CHECK_EQ_ARRAY(walk, forward[0], 3); \
        CHECK(!morfo_prev_permutation(walk, 3)); \
        CHECK_EQ_ARRAY(walk, forward[5], 3); \
        for (int step = 5; step > 0; step--) { \
            CHECK(morfo_prev_permutation(walk, 3)); \
            CHECK_EQ_ARRAY(walk, forward[step - 1], 3); \
        } \
        T duplicates[] = {1, 1, 2}; \
        const T distinct_forward[3][3] = {{1, 1, 2}, {1, 2, 1}, {2, 1, 1}}; \
        int visited = 0; \
        do { \
            CHECK(visited < 3); \
            CHECK_EQ_ARRAY(duplicates, distinct_forward[visited], 3); \
            visited++; \
        } while (morfo_next_permutation(duplicates, 3)); \
        CHECK(visited == 3); \
        T lone = 5; \
        CHECK(!morfo_next_permutation(&lone, 1)); \
        CHECK(!morfo_prev_permutation(&lone, 1)); \
        CHECK(!morfo_next_permutation(&lone, 0)); \
        CHECK(!morfo_prev_permutation(&lone, 0)); \
        CHECK(lone == (T)5); \
    }

ARM(int, int)
ARM(long, long)
ARM(longlong, long long)
ARM(double, double)
ARM(float, float)
ARM(char, char)

int main() {
    arm_int();
    arm_long();
    arm_longlong();
    arm_double();
    arm_float();
    arm_char();
    return morfo_test_report();
}
