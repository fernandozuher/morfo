/**
 * Returns the number of bits needed to write `n` — the position of its
 * highest one bit plus one — and 0 for 0. bitWidth(10) is 4.
 *
 * JavaScript spells it as a subtraction, `32 - Math.clz32(n)`: correct,
 * and a width written into the call site, or `n.toString(2).length`, a
 * string allocation that answers 1 for 0 and counts a minus sign for a
 * negative.
 *
 * The domain is the 32 bits the bitwise operators already work in, as
 * popcount() takes. A negative `n` is its two's-complement form, whose
 * top bit is set, so its width is 32. An argument outside 32 bits, or
 * one with a fraction, is a RangeError rather than the silent truncation
 * `n | 0` would perform. O(1): one leading-zero count.
 *
 *   const bits = bitWidth(largestId);
 *
 * See docs/modules/math.md.
 */
export function bitWidth(n) {
  if ((n | 0) !== n) {
    throw new RangeError(
      `morfo.bitWidth: n must be a 32-bit integer, got ${n}`,
    );
  }
  return 32 - Math.clz32(n);
}
