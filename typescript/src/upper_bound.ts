import type { Ordered } from './ordered.ts';

/**
 * Returns the first index of the ascending-sorted `values` whose element
 * is greater than `x` — the insertion point that puts `x` after its
 * equals.
 *
 * The companion of lowerBound(), and it qualifies for the same reason:
 * TypeScript ships no binary search, so this loop is hand-written at
 * every call site with the `(lo + hi) >> 1` midpoint that truncates to
 * 32 bits. The one difference from lowerBound is the comparison — `<=`
 * here, `<` there — which is exactly the difference readers get wrong.
 *
 * Empty input answers 0, an `x` above every element answers the length,
 * and an unsorted input gives an unspecified index rather than throwing.
 *
 *   const past = upperBound(scores, 100);
 *   const howMany = past - lowerBound(scores, 100);
 *
 * See docs/modules/search.md.
 */
export function upperBound<T>(
  values: readonly T[] & readonly Ordered[],
  x: T,
): number;
export function upperBound<T>(values: readonly T[], x: T): number {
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
