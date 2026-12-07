/**
 * Returns `k` elements drawn from `values` without replacement, leaving
 * `values` in the order it was given.
 *
 * The fold is shuffle-then-slice, which reorders the caller's own data as
 * a side effect and costs O(n) where O(k) is available. sample is the
 * partial Fisher-Yates draw with the swaps recorded in a map instead of
 * in the input, so it touches k positions and the input is never read as
 * changed.
 *
 * Uniform over the k-subsets, drawing from Math.random(): the host's own
 * generator, which is **not** suitable where unpredictability matters.
 * `k` must be an integer in [0, values.length] — anything else throws
 * RangeError — and k === 0 gives an empty array.
 *
 *   const jury = sample(candidates, 12);
 *
 * See docs/modules/collections.md.
 */
export function sample<T>(values: readonly T[], k: number): T[] {
  const n = values.length;
  if (!Number.isInteger(k) || k < 0 || k > n) {
    throw new RangeError(
      `morfo.sample: k must be an integer in [0, ${n}], got ${k}`,
    );
  }

  // Fisher-Yates over a virtual copy: `moved` holds only the positions
  // the draw has already written to, so the space is O(k), not O(n).
  const moved = new Map<number, number>();
  const drawn: T[] = [];

  for (let i = 0; i < k; i++) {
    const j = i + Math.floor(Math.random() * (n - i));
    drawn.push(values[moved.get(j) ?? j]);
    moved.set(j, moved.get(i) ?? i);
  }

  return drawn;
}
