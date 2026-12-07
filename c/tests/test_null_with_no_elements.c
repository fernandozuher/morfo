/*
 * A null pointer with a count of zero is an empty array: the guarding asserts
 * say so (`n == 0 || v != nullptr`), and it is what a caller holds when nothing
 * was allocated. Mutants that narrowed those asserts survived until this file.
 */
#include "morfo_test.h"

#include "morfo/math.h"
#include "morfo/search.h"

#define CHECK_SEARCHES(T) do { \
    const T *none = nullptr; \
    const T one[] = {(T)1}; \
    CHECK(morfo_lower_bound(none, 0, (T)1) == 0); \
    CHECK(morfo_upper_bound(none, 0, (T)1) == 0); \
    CHECK(!morfo_binary_search(none, 0, (T)1)); \
    CHECK(morfo_search(none, 0, none, 0) == 0); \
    CHECK(morfo_search(one, 1, none, 0) == 0); \
    CHECK(morfo_search(none, 0, one, 1) == 0); \
} while (0)

#define CHECK_SUM(T, RESULT) do { \
    const T *none = nullptr; \
    CHECK(morfo_sum(none, 0) == (RESULT)0); \
} while (0)

#define CHECK_FOLDS(T) do { \
    const T *none = nullptr; \
    CHECK(morfo_gcd(none, 0) == (T)0); \
    CHECK(morfo_lcm(none, 0) == (T)1); \
} while (0)

int main() {
    CHECK_SEARCHES(int);
    CHECK_SEARCHES(long);
    CHECK_SEARCHES(long long);
    CHECK_SEARCHES(double);
    CHECK_SEARCHES(float);
    CHECK_SEARCHES(char);

    CHECK_SUM(int, long long);
    CHECK_SUM(long, long long);
    CHECK_SUM(long long, long long);
    CHECK_SUM(double, double);
    CHECK_SUM(float, double);

    CHECK_FOLDS(int);
    CHECK_FOLDS(long);
    CHECK_FOLDS(long long);
    return morfo_test_report();
}
