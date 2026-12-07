/**
 * Returns how many bits are set in `n`, read as a 32-bit integer.
 *
 * JavaScript's numbers are doubles and it has no bit count, so the folds
 * are `n.toString(2).replace(/0/g, '').length` — a string allocation and
 * two scans to count bits — and a `while (n) { count += n & 1; n >>>= 1 }`
 * loop that runs 32 times. popcount() is the branchless SWAR fold: a
 * fixed handful of shifts and masks, no allocation.
 *
 * The domain is the 32 bits the bitwise operators already work in. An
 * argument outside it, or one with a fraction, is a RangeError rather
 * than the silent truncation `n | 0` would perform on it. A negative `n`
 * counts the bits of its two's-complement form, as `&` reads it, so
 * popcount(-1) is 32. popcount(0) is 0.
 *
 *   const bits = popcount(mask);
 *
 * See docs/modules/math.md.
 */
export function popcount(n) {
  if ((n | 0) !== n) {
    throw new RangeError(
      `morfo.popcount: n must be a 32-bit integer, got ${n}`,
    );
  }

  let bits = n | 0;
  bits = bits - ((bits >>> 1) & 0x55555555);
  bits = (bits & 0x33333333) + ((bits >>> 2) & 0x33333333);
  bits = (bits + (bits >>> 4)) & 0x0f0f0f0f;
  return Math.imul(bits, 0x01010101) >>> 24;
}
