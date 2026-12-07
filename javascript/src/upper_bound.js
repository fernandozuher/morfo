/**
 * Returns the first index in `values` whose element is greater than `x`
 * — the insertion point that puts `x` after its equals.
 *
 * The other half of lowerBound(), and it exists for the same reason:
 * JavaScript has no binary search, so both bounds are hand-written at
 * every call site, and the hand-written midpoint `(lo + hi) >> 1`
 * truncates to 32 bits. The one-character difference between the two
 * loops — `<` against `<=` — is the other thing that gets written the
 * wrong way round.
 *
 * `values` must already be sorted ascending; an unsorted array gives an
 * unspecified index, never a crash. Empty input gives 0, and an `x`
 * above every element gives `values.length`.
 *
 *   const afterEquals = upperBound(scores, target);
 *
 * See docs/modules/search.md.
 */
export function upperBound(values, x) {
  let lo = 0;
  let hi = values.length;
  while (lo < hi) {
    const mid = lo + Math.floor((hi - lo) / 2);
    if (values[mid] <= x) {
      lo = mid + 1;
    } else {
      hi = mid;
    }
  }
  return lo;
}
