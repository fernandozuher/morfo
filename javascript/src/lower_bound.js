/**
 * Returns the first index at which `x` could be inserted into `values`
 * and leave it sorted — the first position whose element is not less
 * than `x`.
 *
 * JavaScript ships no binary search at all, so the alternative is the
 * same five-line loop rewritten at every call site, and usually written
 * with `(lo + hi) >> 1`. That midpoint is not merely an overflow risk:
 * `>>` truncates to 32 bits, so once `lo + hi` passes 2^31 - 1 the
 * midpoint comes back negative and the loop stops converging. The
 * midpoint here is `lo + Math.floor((hi - lo) / 2)`, exact for every
 * length an array can reach.
 *
 * `values` must already be sorted ascending; an unsorted array gives an
 * unspecified index, never a crash. Empty input gives 0, and an `x`
 * above every element gives `values.length`.
 *
 * The half-open range [lowerBound(values, x), upperBound(values, x)) is
 * exactly the run of elements equal to `x`, so its length counts them.
 *
 *   const first = lowerBound(scores, target);
 *   const howMany = upperBound(scores, target) - first;
 *
 * See docs/modules/search.md.
 */
export function lowerBound(values, x) {
  let lo = 0;
  let hi = values.length;
  while (lo < hi) {
    const mid = lo + Math.floor((hi - lo) / 2);
    if (values[mid] < x) {
      lo = mid + 1;
    } else {
      hi = mid;
    }
  }
  return lo;
}
