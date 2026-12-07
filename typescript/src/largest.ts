import { nthElement } from './nth_element.ts';
import type { Ordered } from './ordered.ts';

/**
 * Returns the `k` largest elements of `values`, in descending order —
 * the top of a ranking without sorting the rest.
 *
 * The fold is `[...values].sort((a, b) => b - a).slice(0, k)`, which
 * sorts the whole sequence, O(n log n), to keep a prefix, and is one
 * forgotten comparator away from ordering numbers as strings. largest
 * copies the input, runs nthElement on the copy at `length - k` so the
 * k largest stand from there on, and sorts only those: O(n + k log k) on
 * average, O(n) space for the copy. Elements are compared with `<`.
 *
 * `values` may be any iterable and is never modified. `k` must be an
 * integer of at least 0, or it throws RangeError; a `k` at or past the
 * length gives every element, sorted largest first — Python's
 * nlargest() answer, not an error. Which of several equal elements at
 * the boundary is kept is unspecified.
 *
 *   const leaders = largest(scores, 10);
 *
 * See docs/modules/collections.md.
 */
export function largest<T>(
  values: Iterable<T> & Iterable<Ordered>,
  k: number,
): T[];
export function largest<T>(values: Iterable<T>, k: number): T[] {
  if (!Number.isInteger(k) || k < 0) {
    throw new RangeError(
      `morfo.largest: k must be an integer of at least 0, got ${k}`,
    );
  }
  let top = [...values];
  if (k < top.length) {
    const from = top.length - k;
    if (k > 0) {
      nthElement(top as Ordered[], from);
    }
    top = top.slice(from);
  }
  return top.sort(descending);
}

function descending<T>(a: T, b: T): number {
  return b < a ? -1 : a < b ? 1 : 0;
}
