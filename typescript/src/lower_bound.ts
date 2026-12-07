import type { Ordered } from './ordered.ts';

/**
 * Returns the first index of the ascending-sorted `values` whose element
 * is not less than `x` — the insertion point that keeps `values` sorted
 * and puts `x` before its equals.
 *
 * TypeScript has no binary search at all, so the alternative is the same
 * five-line loop written at every call site, once per bound, and usually
 * written with the `(lo + hi) >> 1` midpoint: not just an overflow but a
 * silent truncation to 32 bits. lowerBound halves the range with
 * `lo + Math.floor((hi - lo) / 2)`, which cannot overflow.
 *
 * The half-open range [lowerBound(v, x), upperBound(v, x)) is exactly the
 * run of elements equal to `x`, so its length is how many there are.
 *
 * Empty input answers 0, an `x` above every element answers the length,
 * and an unsorted input gives an unspecified index rather than throwing.
 * Elements are compared with `<`, so mixed types follow JavaScript's own
 * coercion.
 *
 *   const first = lowerBound(scores, 100);
 *   const howMany = upperBound(scores, 100) - first;
 *
 * See docs/modules/search.md.
 */
export function lowerBound<T>(
  values: readonly T[] & readonly Ordered[],
  x: T,
): number;
export function lowerBound<T>(values: readonly T[], x: T): number {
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
