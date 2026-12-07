/**
 * Returns how many zero bits sit below the lowest set bit of `n`, read
 * as a 32-bit integer.
 *
 * The JavaScript fold is `31 - Math.clz32(n & -n)`, which is correct,
 * unreadable, and wrong for 0: clz32(0) is 32, so it answers -1 where
 * every language that ships this answers the width. trailingZeros(0) is
 * 32 here — the whole 32-bit word is zeros below a bit that is not
 * there — matching Math.clz32's own domain and C's stdc_trailing_zeros.
 *
 * An argument outside the 32-bit range, or one with a fraction, is a
 * RangeError rather than the silent truncation `n | 0` would perform. A
 * negative `n` is read in two's complement, as `&` reads it.
 *
 *   const alignment = trailingZeros(offset);
 *
 * See docs/modules/math.md.
 */
export function trailingZeros(n) {
  if ((n | 0) !== n) {
    throw new RangeError(
      `morfo.trailingZeros: n must be a 32-bit integer, got ${n}`,
    );
  }

  const bits = n | 0;
  if (bits === 0) {
    return 32;
  }
  // `bits & -bits` isolates the lowest set bit; its position is the count.
  return 31 - Math.clz32(bits & -bits);
}
