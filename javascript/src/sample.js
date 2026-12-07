/**
 * Returns `k` elements drawn from `values` without replacement, each
 * subset equally likely.
 *
 * The fold is shuffle-then-slice, `shuffle(values).slice(0, k)`, which
 * reorders the caller's own array as a side effect — a bug that surfaces
 * later, in whatever else was reading it — and does O(n) work to answer
 * an O(k) question. sample() never touches `values`: it runs the swaps
 * of a Fisher-Yates shuffle against a map holding only the positions
 * that moved, so drawing 10 of a million costs 10 steps.
 *
 * Elements come back in random order, not input order. `k` below 0 or
 * above the length is a RangeError, and `k` of 0 gives an empty array.
 *
 *   const jury = sample(candidates, 12);
 *
 * See docs/modules/collections.md.
 */
export function sample(values, k) {
  const n = values.length;
  if (!Number.isInteger(k) || k < 0 || k > n) {
    throw new RangeError(
      `morfo.sample: k must be an integer in [0, ${n}], got ${k}`,
    );
  }

  // A Fisher-Yates shuffle of the index array, with only the positions
  // it has actually disturbed stored; the untouched ones are their own
  // index. Nothing is read from `values` but the k drawn elements.
  const moved = new Map();
  const drawn = [];
  for (let i = 0; i < k; i++) {
    const j = i + Math.floor(Math.random() * (n - i));
    drawn.push(values[moved.get(j) ?? j]);
    moved.set(j, moved.get(i) ?? i);
  }
  return drawn;
}
