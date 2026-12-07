/**
 * Returns the number of bits needed to write the 32-bit integer `n` —
 * the position of its highest one bit plus one — and 0 for 0.
 * bitWidth(10) is 4.
 *
 * TypeScript spells it as a subtraction, `32 - Math.clz32(n)`: correct,
 * and a width written into the call site, or `n.toString(2).length`, a
 * string allocation that answers 1 for 0 and counts a minus sign for a
 * negative.
 *
 * The domain is `n | 0`, as popcount takes: a negative `n` is its two's
 * complement, whose top bit is set, so its width is 32, and an argument
 * that is not an integer or does not fit in 32 bits throws RangeError
 * rather than being silently truncated. O(1): one leading-zero count.
 *
 *   const bits = bitWidth(largestId);
 *
 * See docs/modules/math.md.
 */
export function bitWidth(n: number): number {
  if (!Number.isInteger(n) || (n | 0) !== n) {
    throw new RangeError(`morfo.bitWidth: expected a 32-bit integer, got ${n}`);
  }
  return 32 - Math.clz32(n);
}
