/* morfo_or_if_nullptr, its argument-list form, and morfo_or_if_falsy per arm. */
#include <limits.h>
#include <math.h>

#include "morfo_arms.h"
#include "morfo_test.h"

#include "morfo/nullish.h"

static int a_value = 1;
static int b_value = 2;

static int a_calls;
static int b_calls;
static int *get_nothing() { a_calls++; return nullptr; }
static int *get_b() { b_calls++; return &b_value; }

static void test_or_if_nullptr() {
    void *mixed[] = {nullptr, &a_value, &b_value};
    CHECK(morfo_or_if_nullptr(mixed, 3) == &a_value);
    void *all_null[] = {nullptr, nullptr};
    CHECK(morfo_or_if_nullptr(all_null, 2) == nullptr);
    CHECK(morfo_or_if_nullptr(mixed, 0) == nullptr);
    CHECK(morfo_or_if_nullptr(nullptr, 0) == nullptr);
}

static void test_or_if_nullptr_of() {
    int *first = morfo_or_if_nullptr_of(&a_value);
    CHECK(first == &a_value);
    CHECK(morfo_or_if_nullptr_of((int *)nullptr) == nullptr);

    int *none = nullptr;
    int *second = morfo_or_if_nullptr_of(none, &b_value);
    CHECK(second == &b_value);
    CHECK(morfo_or_if_nullptr_of(&a_value, &b_value) == &a_value);
    CHECK(morfo_or_if_nullptr_of(none, none, none, none, none, none, none, &b_value) == &b_value);
    CHECK(morfo_or_if_nullptr_of(none, none) == nullptr);

    double real = 1.5;
    double *found = morfo_or_if_nullptr_of((double *)nullptr, &real);
    CHECK(found == &real);

    a_calls = 0;
    b_calls = 0;
    int *got = morfo_or_if_nullptr_of(get_nothing(), get_b());
    CHECK(got == &b_value);
    CHECK(a_calls == 1 && b_calls == 1);
}

#define T int
#define SUFFIX int
#define ON(i) ((T)((i) + 1))
#define OFF ((T)0)
#define RET T
#include "arms_nullish.inc"
#undef T
#undef SUFFIX
#undef ON
#undef OFF
#undef RET

#define T long
#define SUFFIX long
#define ON(i) ((T)((i) + 1))
#define OFF ((T)0)
#define RET T
#include "arms_nullish.inc"
#undef T
#undef SUFFIX
#undef ON
#undef OFF
#undef RET

#define T long long
#define SUFFIX longlong
#define ON(i) ((T)((i) + 1))
#define OFF ((T)0)
#define RET T
#include "arms_nullish.inc"
#undef T
#undef SUFFIX
#undef ON
#undef OFF
#undef RET

#define T double
#define SUFFIX double
#define ON(i) ((T)((i) + 1))
#define OFF ((T)0)
#define RET T
#include "arms_nullish.inc"
#undef T
#undef SUFFIX
#undef ON
#undef OFF
#undef RET

#define T float
#define SUFFIX float
#define ON(i) ((T)((i) + 1))
#define OFF ((T)0)
#define RET T
#include "arms_nullish.inc"
#undef T
#undef SUFFIX
#undef ON
#undef OFF
#undef RET

#define T bool
#define SUFFIX bool
#define ON(i) (true)
#define OFF (false)
#define RET bool
#include "arms_nullish.inc"
#undef T
#undef SUFFIX
#undef ON
#undef OFF
#undef RET

static char mutable_words[8][2] = {"a", "b", "c", "d", "e", "f", "g", "h"};
static char mutable_empty[1] = "";

#define T char *
#define SUFFIX str
#define ON(i) (mutable_words[i])
#define OFF (mutable_empty)
#define RET char *
#include "arms_nullish.inc"
#undef T
#undef SUFFIX
#undef ON
#undef OFF
#undef RET

static const char *const const_words[8] = {"s", "t", "u", "v", "w", "x", "y", "z"};
static const char *const const_empty = "";

#define T const char *
#define SUFFIX cstr
#define ON(i) (const_words[i])
#define OFF (const_empty)
#define RET const char *
#include "arms_nullish.inc"
#undef T
#undef SUFFIX
#undef ON
#undef OFF
#undef RET

static void test_bool_arm() {
    bool v[2] = {false, false};
    static_assert(TYPE_IS(morfo_or_if_falsy(v[0], v[1]), bool));
    CHECK(morfo_or_if_falsy(false, true) == true);
    CHECK(morfo_or_if_falsy(true, false) == true);
    CHECK(morfo_or_if_falsy(false, false) == false);
    CHECK(morfo_or_if_falsy(false, false, false, false, false, false, false, true) == true);
    CHECK(morfo_or_if_falsy(false, false, false, false, false, false, false, false) == false);
}

static void test_string_arms() {
    char empty_buffer[] = "";
    char word_buffer[] = "word";
    char *empty = empty_buffer;
    char *word = word_buffer;
    char *null_text = nullptr;
    const char *const_word = "const";

    /* Text the caller may write to comes back as text it may write to. */
    static_assert(TYPE_IS(morfo_or_if_falsy(word, word), char *));
    static_assert(TYPE_IS(morfo_or_if_falsy(word, "literal"), char *));
    static_assert(TYPE_IS(morfo_or_if_falsy(word, nullptr), char *));
    static_assert(TYPE_IS(morfo_or_if_falsy(word, word_buffer, empty_buffer), char *));
    /* One argument that is const, wherever it sits, and so is the answer. */
    static_assert(TYPE_IS(morfo_or_if_falsy(const_word, const_word), const char *));
    static_assert(TYPE_IS(morfo_or_if_falsy(const_word, word), const char *));
    static_assert(TYPE_IS(morfo_or_if_falsy(word, const_word), const char *));
    static_assert(TYPE_IS(morfo_or_if_falsy(word, const_word, word), const char *));
    static_assert(TYPE_IS(morfo_or_if_falsy(word, word, word, word, word, word, word, const_word),
                          const char *));

    char *writable = morfo_or_if_falsy(empty, word);
    writable[0] = 'W';
    CHECK(strcmp(word, "Word") == 0);
    writable[0] = 'w';
    CHECK(morfo_or_if_falsy(word, const_word) == word);
    CHECK(morfo_or_if_falsy(empty, const_word) == const_word);
    CHECK(morfo_or_if_falsy(empty, const_word, word) == const_word);
    CHECK(morfo_or_if_falsy(empty, empty, const_word) == const_word);

    CHECK(morfo_or_if_falsy(empty, word) == word);
    CHECK(morfo_or_if_falsy(word, empty) == word);
    CHECK(morfo_or_if_falsy(null_text, word) == word);
    CHECK(morfo_or_if_falsy(const_word, word) == const_word);
    CHECK(morfo_or_if_falsy((const char *)empty, const_word) == const_word);
    CHECK(morfo_or_if_falsy(empty, null_text) == nullptr);
    CHECK(morfo_or_if_falsy(null_text, empty) == empty);
    CHECK(morfo_or_if_falsy(empty, empty, empty, empty, empty, empty, empty, word) == word);
    CHECK(strcmp(morfo_or_if_falsy("", "fallback"), "fallback") == 0);
}

/* "NaN is truthy, in all ten", nullish.md; -0.0 is a zero, so falsy. */
static void test_float_falsy_set() {
    const double nan_value = NAN;
    const double negative_zero = -0.0;
    CHECK(isnan(morfo_or_if_falsy(nan_value, 1.0)));
    CHECK(morfo_or_if_falsy(negative_zero, 1.0) == 1.0);
    const float nan_float = NAN;
    const float negative_float_zero = -0.0f;
    CHECK(isnan(morfo_or_if_falsy(nan_float, 1.0f)));
    CHECK(morfo_or_if_falsy(negative_float_zero, 1.0f) == 1.0f);
}

static void test_boundaries() {
    CHECK(morfo_or_if_falsy(INT_MIN, 1) == INT_MIN);
    CHECK(morfo_or_if_falsy(LLONG_MIN, 1LL) == LLONG_MIN);
    int first = 0, second = 5;
    CHECK(morfo_or_if_falsy(first++, second++) == 5);
    CHECK(first == 1 && second == 6);
}

int main() {
    test_or_if_nullptr();
    test_or_if_nullptr_of();
    arm_int();
    arm_long();
    arm_longlong();
    arm_double();
    arm_float();
    arm_bool();
    arm_str();
    arm_cstr();
    test_bool_arm();
    test_string_arms();
    test_float_falsy_set();
    test_boundaries();
    return morfo_test_report();
}
