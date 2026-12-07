/**
 * Returns whether `values` is in ascending order, comparing each element
 * with the one before it.
 *
 * JavaScript has no answer to this at all, so it is written inline as
 * `values.every((v, i) => i === 0 || values[i - 1] <= v)` — an index
 * arithmetic and a boundary case per call site, and one that only works
 * on an array, where isSorted() consumes any iterable once and so reads
 * a generator too.
 *
 * Non-strict: equal neighbours are sorted, and empty or single-element
 * input is sorted. The test is `previous <= value`, so a NaN anywhere
 * makes its two comparisons false and the sequence is reported unsorted
 * — JavaScript's own answer about NaN's place in an order, not a special
 * case. Returns at the first pair out of order.
 *
 * With `cmp`, shaped as Array.prototype.sort's, the question is whether
 * a sort with that comparator would leave the order as it is:
 * `cmp(previous, value)` must not be positive for any neighbouring pair,
 * so `isSorted(values, (a, b) => b - a)` asks for descending order. A
 * comparator answering NaN counts as 0, as sort() reads it.
 *
 *   if (!isSorted(scores)) sort(scores);
 *   const newestFirst = isSorted(posts, (a, b) => b.date - a.date);
 *
 * See docs/modules/collections.md.
 */
export function isSorted(values, cmp) {
  let previous;
  let first = true;
  for (const value of values) {
    if (
      !first &&
      (cmp === undefined ? !(previous <= value) : cmp(previous, value) > 0)
    ) {
      return false;
    }
    previous = value;
    first = false;
  }
  return true;
}
