import type { Ordered } from './ordered.ts';

/**
 * Returns whether `values` is in ascending order, comparing each element
 * with the one before it. Non-strict: equal neighbours are sorted.
 *
 * TypeScript has no is-sorted, so the fold indexes into the array from
 * inside every() — `values.every((v, i) => i === 0 || values[i - 1] <= v)`
 * — which is three chances to get a boundary wrong for a question with a
 * one-word name, and which does not work on a generator at all. isSorted
 * consumes `values` once, so it does.
 *
 * Empty input and a single element are sorted. Neighbours are compared
 * with `<=`, so a NaN anywhere makes its two comparisons false and the
 * sequence is not sorted — the host's own answer, not a special case.
 * Returns at the first pair out of order.
 *
 * With `cmp`, shaped as Array.prototype.sort's, the question is whether
 * a sort with that comparator would leave the order as it is:
 * `cmp(previous, value)` must not be positive for any neighbouring pair,
 * so `isSorted(values, (a, b) => b - a)` asks for descending order. A
 * comparator answering NaN counts as 0, as sort() reads it.
 *
 *   if (!isSorted(arr)) sort(arr);
 *   const newestFirst = isSorted(posts, (a, b) => b.date - a.date);
 *
 * See docs/modules/collections.md.
 */
export function isSorted<T>(values: Iterable<T> & Iterable<Ordered>): boolean;
export function isSorted<T>(
  values: Iterable<T>,
  cmp: (a: T, b: T) => number,
): boolean;
export function isSorted<T>(
  values: Iterable<T>,
  cmp?: (a: T, b: T) => number,
): boolean {
  let previous: T;
  let started = false;

  for (const value of values) {
    if (
      started &&
      (cmp === undefined ? !(previous! <= value) : cmp(previous!, value) > 0)
    ) {
      return false;
    }
    previous = value;
    started = true;
  }

  return true;
}
