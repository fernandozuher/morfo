import { nthElement } from './nth_element.ts';
import type { Ordered } from './ordered.ts';

/**
 * Returns the `k` smallest elements of `values`, in ascending order —
 * the top of a ranking without sorting the rest.
 *
 * The fold is `[...values].sort((a, b) => a - b).slice(0, k)`, which
 * sorts the whole sequence, O(n log n), to keep a prefix, and is one
 * forgotten comparator away from ordering numbers as strings. smallest
 * copies the input, runs nthElement on the copy at `k` so the k smallest
 * stand before it, and sorts only those: O(n + k log k) on average, O(n)
 * space for the copy. Elements are compared with `<`.
 *
 * `values` may be any iterable and is never modified. `k` must be an
 * integer of at least 0, or it throws RangeError; a `k` at or past the
 * length gives every element, sorted — Python's nsmallest() answer, not
 * an error. Which of several equal elements at the boundary is kept is
 * unspecified.
 *
 *   const podium = smallest(times, 3);
 *
 * See docs/modules/collections.md.
 */
export function smallest<T>(
  values: Iterable<T> & Iterable<Ordered>,
  k: number,
): T[];
export function smallest<T>(values: Iterable<T>, k: number): T[] {
  if (!Number.isInteger(k) || k < 0) {
    throw new RangeError(
      `morfo.smallest: k must be an integer of at least 0, got ${k}`,
    );
  }
  const copy = [...values];
  if (k < copy.length) {
    nthElement(copy as Ordered[], k);
    copy.length = k;
  }
  return copy.sort(ascending);
}

function ascending<T>(a: T, b: T): number {
  return a < b ? -1 : b < a ? 1 : 0;
}
