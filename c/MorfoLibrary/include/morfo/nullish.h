#ifndef MORFO_NULLISH_H
#define MORFO_NULLISH_H

#include <stddef.h>
#include <string.h>

/*
 * Nullish coalescing and falsy-aware selection utilities.
 *
 * morfo_or_if_nullptr: returns the first non-nullptr pointer in an array
 * morfo_or_if_nullptr_of: the same over an argument list
 * morfo_or_if_falsy: returns the first truthy value among 2 to 8, where falsy is
 *   0, false, an empty string, or nullptr — morfo's falsy definition, same
 *   as every other port. See docs/modules/nullish.md.
 */

/*
 * Returns the first pointer from an array of void* that is not nullptr.
 * If every pointer is nullptr, returns nullptr.
 */
void* morfo_or_if_nullptr(void** values, size_t count);

/*
 * Returns the first of one or more pointers that is not nullptr, for the
 * case where they are separate variables rather than an array:
 *
 *   int *port = morfo_or_if_nullptr_of(cli_port, env_port, &default_port);
 *
 * The arguments are gathered into a compound literal of void * and handed
 * to morfo_or_if_nullptr with their count, so each is evaluated exactly
 * once -- the second literal sits inside sizeof, which does not evaluate
 * it. Any object pointer converts to void * and back without a cast, so
 * the result can be assigned straight to the pointer type the caller holds.
 */
#define morfo_or_if_nullptr_of(...) \
    morfo_or_if_nullptr((void *[]){__VA_ARGS__}, \
        sizeof((void *[]){__VA_ARGS__}) / sizeof(void *))

/*
 * The binary step that morfo_or_if_falsy nests, one per type it dispatches
 * on. Inlined rather than compiled into the library, so morfo_or_if_falsy
 * costs a comparison per argument instead of a call. Numeric falsy is `== 0`;
 * `bool` falsy is `false`; a string is falsy when nullptr or empty, and is
 * `char *` when every argument is and `const char *` when one is not. Prefer
 * the morfo_or_if_falsy(...) macro below over calling these directly.
 */
static inline int morfo_or2_int(int a, int b) { return a != 0 ? a : b; }
static inline long morfo_or2_long(long a, long b) { return a != 0 ? a : b; }
static inline long long morfo_or2_longlong(long long a, long long b) { return a != 0 ? a : b; }
static inline double morfo_or2_double(double a, double b) { return a != 0 ? a : b; }
static inline float morfo_or2_float(float a, float b) { return a != 0 ? a : b; }
static inline bool morfo_or2_bool(bool a, bool b) { return a ? a : b; }
static inline const char *morfo_or2_str(const char *a, const char *b) {
    return (a != nullptr && a[0] != '\0') ? a : b;
}
/* Text the caller may write to, handed back as such. */
static inline char *morfo_or2_text(char *a, char *b) {
    return (a != nullptr && a[0] != '\0') ? a : b;
}

/*
 * Returns the first truthy of 2 to 8 values, where falsy is 0, false, an
 * empty string, or nullptr:
 *
 *   int charged = bon_appetit(&data);
 *   int shown = morfo_or_if_falsy(charged, 0);  // 0 if nothing was overcharged
 *
 * Every argument converts to the type of the *first* one, which is the
 * one _Generic dispatches on — matching morfo_max_of. There is no
 * mixed-type form: unlike the dynamically typed ports, C has no way to
 * return "an int or a string" from one call without erasing the type, so
 * a call site needing that (e.g. printing "Bon Appetit" when nothing was
 * charged) still needs its own if/else. See the "Mixed-type call sites"
 * note in docs/modules/nullish.md.
 */
#define morfo_or_if_falsy(...) \
    MORFO_OR_PICK_(__VA_ARGS__, \
        MORFO_OR_8_, MORFO_OR_7_, MORFO_OR_6_, MORFO_OR_5_, \
        MORFO_OR_4_, MORFO_OR_3_, MORFO_OR_2_)(__VA_ARGS__)

/* The arm name lands in the 9th slot only for the right argument count. */
#define MORFO_OR_PICK_(a1, a2, a3, a4, a5, a6, a7, a8, NAME, ...) NAME

/*
 * Every step dispatches on the first argument, so every argument is judged
 * in that type: a step dispatching on its own first operand would call 0.5
 * truthy in a `double` and hand it to an `int` as 0.
 *
 * Text is the one type that asks the other arguments something: whether
 * one of them is `const char *`, which `text` has the type of when one is
 * (MORFO_OR_TEXT_ below). Then the answer is const too; otherwise a
 * `char *` first argument gets a `char *` back, and
 * `char *s = morfo_or_if_falsy(p, q);` discards no qualifier.
 */
#define MORFO_OR_STEP_(first, text, best, next) \
    (_Generic((first), \
        int: morfo_or2_int, \
        long: morfo_or2_long, \
        long long: morfo_or2_longlong, \
        double: morfo_or2_double, \
        float: morfo_or2_float, \
        bool: morfo_or2_bool, \
        char *: _Generic((text), const char *: morfo_or2_str, default: morfo_or2_text), \
        const char *: morfo_or2_str \
    )((best), (next)))

/*
 * An expression with the type of `rest` when `next` is not `const char *`,
 * and of `const char *` when it is. It sits in a controlling expression
 * only, so nothing in it is evaluated.
 */
#define MORFO_OR_TEXT_(rest, next) \
    _Generic((next), const char *: (const char *)nullptr, default: (rest))
#define MORFO_OR_TEXT_2_(a, b) MORFO_OR_TEXT_(a, b)
#define MORFO_OR_TEXT_3_(a, b, c) MORFO_OR_TEXT_(MORFO_OR_TEXT_2_(a, b), c)
#define MORFO_OR_TEXT_4_(a, b, c, d) MORFO_OR_TEXT_(MORFO_OR_TEXT_3_(a, b, c), d)
#define MORFO_OR_TEXT_5_(a, b, c, d, e) MORFO_OR_TEXT_(MORFO_OR_TEXT_4_(a, b, c, d), e)
#define MORFO_OR_TEXT_6_(a, b, c, d, e, f) MORFO_OR_TEXT_(MORFO_OR_TEXT_5_(a, b, c, d, e), f)
#define MORFO_OR_TEXT_7_(a, b, c, d, e, f, g) \
    MORFO_OR_TEXT_(MORFO_OR_TEXT_6_(a, b, c, d, e, f), g)
#define MORFO_OR_TEXT_8_(a, b, c, d, e, f, g, h) \
    MORFO_OR_TEXT_(MORFO_OR_TEXT_7_(a, b, c, d, e, f, g), h)

#define MORFO_OR_2_(a, b) MORFO_OR_STEP_(a, MORFO_OR_TEXT_2_(a, b), a, b)
#define MORFO_OR_3_(a, b, c) \
    MORFO_OR_STEP_(a, MORFO_OR_TEXT_3_(a, b, c), MORFO_OR_2_(a, b), c)
#define MORFO_OR_4_(a, b, c, d) \
    MORFO_OR_STEP_(a, MORFO_OR_TEXT_4_(a, b, c, d), MORFO_OR_3_(a, b, c), d)
#define MORFO_OR_5_(a, b, c, d, e) \
    MORFO_OR_STEP_(a, MORFO_OR_TEXT_5_(a, b, c, d, e), MORFO_OR_4_(a, b, c, d), e)
#define MORFO_OR_6_(a, b, c, d, e, f) \
    MORFO_OR_STEP_(a, MORFO_OR_TEXT_6_(a, b, c, d, e, f), MORFO_OR_5_(a, b, c, d, e), f)
#define MORFO_OR_7_(a, b, c, d, e, f, g) \
    MORFO_OR_STEP_(a, MORFO_OR_TEXT_7_(a, b, c, d, e, f, g), MORFO_OR_6_(a, b, c, d, e, f), g)
#define MORFO_OR_8_(a, b, c, d, e, f, g, h) \
    MORFO_OR_STEP_(a, MORFO_OR_TEXT_8_(a, b, c, d, e, f, g, h), \
                   MORFO_OR_7_(a, b, c, d, e, f, g), h)

#endif
