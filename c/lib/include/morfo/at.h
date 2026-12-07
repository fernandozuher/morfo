#ifndef MORFO_AT_H
#define MORFO_AT_H

#include <assert.h>
#include <stddef.h>

/*
 * Resolves `i` against an array of `n` elements, where a negative index
 * counts from the end: -1 is the last element, -n the first. Asserts that
 * the result lands inside the array.
 *
 * Prefer the morfo_at(v, n, i) macro below over calling this directly.
 */
static inline size_t morfo_at_index_(size_t n, ptrdiff_t i) {
    const ptrdiff_t resolved = i < 0 ? i + (ptrdiff_t)n : i;
    assert(resolved >= 0 && resolved < (ptrdiff_t)n &&
           "morfo_at: index out of range");
    return (size_t)resolved;
}

/*
 * The element of `v` at `i`, counting from the end when `i` is negative:
 *
 *   size_t n;
 *   int *candles = morfo_readln(int, &n);
 *   int tallest = morfo_at(candles, n, -1);
 *
 * What this has over v[n - 1] is that `n - 1` is size_t arithmetic, so an
 * empty array indexes at SIZE_MAX instead of failing; here the check is
 * signed and catches it. It is only as good as the `n` handed in, though —
 * this is index arithmetic that reports its own mistakes, not bounds
 * checking of the allocation.
 *
 * Unlike the rest of the C port there is no _Generic dispatch and no
 * per-type function: the macro selects nothing, so it works for every
 * element type, structs included. Each of v, n and i is named once, so
 * each is evaluated exactly once.
 *
 * The result is an lvalue, so it is assignable where `v` is mutable. The
 * assert follows the *consumer's* NDEBUG rather than the library's,
 * morfo_at_index_ being static inline in this header.
 */
#define morfo_at(v, n, i) ((v)[morfo_at_index_((n), (i))])

#endif
