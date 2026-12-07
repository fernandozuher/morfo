#ifndef MORFO_SATURATING_ADD_H
#define MORFO_SATURATING_ADD_H

/*
 * a + b, clamped at the type's own bounds instead of overflowing:
 * morfo_saturating_add(INT_MAX, 1) is INT_MAX, and the signed arms clamp
 * downward at INT_MIN, LONG_MIN and LLONG_MIN the same way. The unsigned
 * arms clamp at UINT_MAX, ULONG_MAX and ULLONG_MAX, and cannot go below
 * 0 by adding.
 *
 * **The overflow is detected before it happens.** Signed overflow is
 * undefined behaviour in C, so the usual after-the-fact test — add, then
 * check whether the result came out smaller — is not an option: by then
 * the program has no defined behaviour to test. The addition goes
 * through C23's <stdckdint.h> ckd_add, which computes the mathematically
 * correct sum and reports whether it fits, without ever performing the
 * overflowing operation. That is the same header morfo_lcm uses, and the
 * reason this port requires C23.
 *
 * The arms are the three signed integer types and their unsigned
 * counterparts. There are no float arms — a float has no bound to
 * saturate at, it has an infinity — and no char arm, char not being a
 * type anyone does arithmetic in.
 *
 * Prefer the morfo_saturating_add(a, b) macro below over calling these
 * directly.
 */
int morfo_saturating_add_int(int a, int b);
long morfo_saturating_add_long(long a, long b);
long long morfo_saturating_add_longlong(long long a, long long b);
unsigned int morfo_saturating_add_uint(unsigned int a, unsigned int b);
unsigned long morfo_saturating_add_ulong(unsigned long a, unsigned long b);
unsigned long long morfo_saturating_add_ulonglong(unsigned long long a, unsigned long long b);

/*
 * Dispatches on the type of `a`, so `b` converts to it — put the wider
 * operand first, exactly as in morfo_max_of:
 *
 *   int total = morfo_saturating_add(total, delta);
 *
 * Each of `a` and `b` is named once, so each is evaluated exactly once.
 */
#define morfo_saturating_add(a, b) \
    (_Generic((a), \
        int: morfo_saturating_add_int, \
        long: morfo_saturating_add_long, \
        long long: morfo_saturating_add_longlong, \
        unsigned int: morfo_saturating_add_uint, \
        unsigned long: morfo_saturating_add_ulong, \
        unsigned long long: morfo_saturating_add_ulonglong \
    )((a), (b)))

#endif
