/**
 * Returns how many zero bits sit below the lowest one bit of the 32-bit
 * integer `n`.
 *
 * A single machine instruction everywhere, and TypeScript has no name for
 * it. The corpus fold is `31 - Math.clz32(n & -n)`, which is correct,
 * unreadable, and answers -1 for zero — where the width is the answer
 * every host with the instruction gives.
 *
 * The domain is `n | 0`: a negative `n` is read as its two's complement,
 * and an argument that is not an integer or does not fit in 32 bits
 * throws RangeError rather than being silently truncated.
 * trailingZeros(0) is **32**, the width, matching Math.clz32's own
 * domain.
 *
 *   const align = 1 << trailingZeros(address);
 *
 * See docs/modules/math.md.
 */
export function trailingZeros(n: number): number {
  if (!Number.isInteger(n) || (n | 0) !== n) {
    throw new RangeError(
      `morfo.trailingZeros: expected a 32-bit integer, got ${n}`,
    );
  }

  const bits = n | 0;
  if (bits === 0) {
    return 32;
  }
  // `bits & -bits` keeps only the lowest set bit.
  return 31 - Math.clz32(bits & -bits);
}
