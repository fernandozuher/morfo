/**
 * Returns how many one bits are set in the 32-bit integer `n`.
 *
 * A single machine instruction everywhere, and TypeScript is one of the
 * two ports with no name for it: the folds in the corpus are
 * `n.toString(2).replace(/0/g, '').length` — a string allocation to count
 * bits — and a shift loop that runs 32 times. popcount is the SWAR fold,
 * a handful of masked adds with no branch and no loop.
 *
 * The domain is `n | 0`: a negative `n` counts the bits of its two's
 * complement, so popcount(-1) is 32, and an argument that is not an
 * integer or does not fit in 32 bits throws RangeError rather than being
 * silently truncated. popcount(0) is 0.
 *
 *   const set = popcount(mask);
 *
 * See docs/modules/math.md.
 */
export function popcount(n: number): number {
  if (!Number.isInteger(n) || (n | 0) !== n) {
    throw new RangeError(`morfo.popcount: expected a 32-bit integer, got ${n}`);
  }

  let bits = n | 0;
  bits = bits - ((bits >>> 1) & 0x55555555);
  bits = (bits & 0x33333333) + ((bits >>> 2) & 0x33333333);
  bits = (bits + (bits >>> 4)) & 0x0f0f0f0f;
  return Math.imul(bits, 0x01010101) >>> 24;
}
