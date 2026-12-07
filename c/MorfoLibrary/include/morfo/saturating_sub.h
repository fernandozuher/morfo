#ifndef MORFO_SATURATING_SUB_H
#define MORFO_SATURATING_SUB_H

/*
 * a - b, clamped at the type's own bounds instead of overflowing:
 * morfo_saturating_sub(INT_MIN, 1) is INT_MIN, and the signed arms clamp
 * upward at INT_MAX, LONG_MAX and LLONG_MAX. The unsigned arms clamp at
 * 0, which is the one that catches people out — an unsigned difference
 * that would be negative wraps to a huge number, and here it does not.
 *
 * **The overflow is detected before it happens**, through C23's
 * <stdckdint.h> ckd_sub, for the reason morfo_saturating_add gives: a
 * signed overflow that has already occurred is undefined behaviour and
 * there is nothing left to test.
 *
 * Prefer the morfo_saturating_sub(a, b) macro below over calling these
 * directly.
 */
int morfo_saturating_sub_int(int a, int b);
long morfo_saturating_sub_long(long a, long b);
long long morfo_saturating_sub_longlong(long long a, long long b);
unsigned int morfo_saturating_sub_uint(unsigned int a, unsigned int b);
unsigned long morfo_saturating_sub_ulong(unsigned long a, unsigned long b);
unsigned long long morfo_saturating_sub_ulonglong(unsigned long long a, unsigned long long b);

/*
 * Dispatches on the type of `a`, so `b` converts to it — put the wider
 * operand first, exactly as in morfo_max_of:
 *
 *   unsigned int left = morfo_saturating_sub(capacity, used);
 *
 * Each of `a` and `b` is named once, so each is evaluated exactly once.
 */
#define morfo_saturating_sub(a, b) \
    (_Generic((a), \
        int: morfo_saturating_sub_int, \
        long: morfo_saturating_sub_long, \
        long long: morfo_saturating_sub_longlong, \
        unsigned int: morfo_saturating_sub_uint, \
        unsigned long: morfo_saturating_sub_ulong, \
        unsigned long long: morfo_saturating_sub_ulonglong \
    )((a), (b)))

#endif
