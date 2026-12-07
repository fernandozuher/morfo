/**
 * Yields every consecutive run of `n` elements of `values`, sliding by
 * one — `values.length - n + 1` of them, each exactly `n` long.
 *
 * JavaScript has neither this nor pairwise, so the fold is a loop whose
 * bound is `values.length - n + 1` and whose off-by-one either drops the
 * last window or slices a short one off the end. windows() never yields
 * a short run: a sequence with fewer than `n` elements yields nothing,
 * which is the answer the loop gets wrong in the other direction.
 *
 * Each window is a fresh array, so collecting them is safe, and windows
 * are produced lazily. `n` is checked when windows() is called, not at
 * the first next().
 *
 * `n` below 1 is a RangeError. Empty input yields nothing.
 *
 *   const rises = countIf(windows(prices, 2), ([a, b]) => b > a);
 *
 * See docs/modules/collections.md.
 */
export function windows(values, n) {
  if (!Number.isInteger(n) || n < 1) {
    throw new RangeError('morfo.windows: n must be a positive integer');
  }
  return windowsOf(values, n);
}

function* windowsOf(values, n) {
  for (let i = 0; i + n <= values.length; i++) {
    yield values.slice(i, i + n);
  }
}
