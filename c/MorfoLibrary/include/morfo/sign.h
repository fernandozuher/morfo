#ifndef MORFO_SIGN_H
#define MORFO_SIGN_H

/*
 * -1, 0 or 1, by the sign of `n`. The result is always `int`, not the
 * argument's type: a sign is one of three values, whatever it was read
 * off.
 *
 * The implementation is (n > 0) - (n < 0) — two comparisons and a
 * subtraction, and **no branch**, which is the trick the corpus rows for
 * C and C++ carry with a comment explaining it. C has nothing of its
 * own to reach for here: copysign transfers a sign onto another value
 * rather than reporting one.
 *
 * The float arms answer the same way, which is worth saying out loud
 * because floats have two values the integers do not: -0.0 gives 0, both
 * comparisons being false, and so does a NaN, which compares false
 * against everything. A caller who needs those told apart wants
 * signbit() and isnan(), not a sign.
 *
 * The `char` arm follows the platform's `char`: where it is unsigned
 * (Linux on ARM) a `char` over 127 is positive, and where it is signed
 * (x86, macOS) the same byte is negative.
 *
 * Prefer the morfo_sign(n) macro below over calling these directly.
 */
int morfo_sign_int(int n);
int morfo_sign_long(long n);
int morfo_sign_longlong(long long n);
int morfo_sign_double(double n);
int morfo_sign_float(float n);
int morfo_sign_char(char n);

/*
 * Dispatches on the type of `n` itself, not on a pointer — this is one
 * of the module's scalar operations, like morfo_max_of:
 *
 *   int direction = morfo_sign(target - current);
 *
 * `n` is named once, so it is evaluated exactly once.
 */
#define morfo_sign(n) \
    (_Generic((n), \
        int: morfo_sign_int, \
        long: morfo_sign_long, \
        long long: morfo_sign_longlong, \
        double: morfo_sign_double, \
        float: morfo_sign_float, \
        char: morfo_sign_char \
    )(n))

#endif
