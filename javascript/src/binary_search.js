import { lowerBound } from './lower_bound.js';

/**
 * Returns whether `x` is present in `values`, an array already sorted
 * ascending, in O(log n) comparisons.
 *
 * JavaScript ships no binary search at all, so the membership question
 * is either `values.includes(x)`, a linear scan that ignores the order
 * the caller paid for, or the search loop written by hand. binarySearch()
 * is lowerBound() followed by one equality test, under the name the
 * question has.
 *
 * The bound is found with `<` and the element there is then compared
 * with `===`, so a NaN is never found and `0` finds `-0`. `values` must
 * be sorted ascending; an unsorted array gives an unspecified answer,
 * never a crash. Empty input answers false, and so does an `x` below or
 * above every element.
 *
 *   if (binarySearch(primes, n)) count++;
 *
 * See docs/modules/search.md.
 */
export function binarySearch(values, x) {
  const i = lowerBound(values, x);
  return i < values.length && values[i] === x;
}
