/* Every _Generic arm of morfo/search.h and the headers it gathers. */
#include "morfo_arms.h"
#include "morfo_test.h"

#include "morfo/search.h"

#define T int
#define SUFFIX int
#include "arms_search.inc"
#undef T
#undef SUFFIX

#define T long
#define SUFFIX long
#include "arms_search.inc"
#undef T
#undef SUFFIX

#define T long long
#define SUFFIX longlong
#include "arms_search.inc"
#undef T
#undef SUFFIX

#define T double
#define SUFFIX double
#include "arms_search.inc"
#undef T
#undef SUFFIX

#define T float
#define SUFFIX float
#include "arms_search.inc"
#undef T
#undef SUFFIX

#define T char
#define SUFFIX char
#include "arms_search.inc"
#undef T
#undef SUFFIX

/* A char search is how a string search is spelled in this port. */
static void test_char_over_strings() {
    const char text[] = "hello world";
    const char needle[] = "wor";
    CHECK(morfo_search(text, strlen(text), needle, strlen(needle)) == 6);
    char mutable_text[] = "abc";
    CHECK(morfo_mismatch(mutable_text, 3, "abd", 3) == 2);
}

int main() {
    arm_int();
    arm_long();
    arm_longlong();
    arm_double();
    arm_float();
    arm_char();
    test_char_over_strings();
    return morfo_test_report();
}
