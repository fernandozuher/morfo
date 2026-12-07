import type { Ordered } from './ordered.ts';

/**
 * Rearranges `values` in place so that index `k` holds the element a
 * full ascending sort would put there, with nothing greater before it
 * and nothing smaller after it, and returns that element. The median is
 * `nthElement(values, Math.floor(values.length / 2))`.
 *
 * TypeScript has no selection, so the corpus sorts the whole array to
 * read one position — O(n log n) for an O(n) question — and the sort is
 * easy to get wrong: `values.sort()` with no comparator orders numbers
 * as strings, so [10, 9, 1].sort()[1] is 10. nthElement compares with
 * `<` throughout and never calls Array#sort.
 *
 * Introselect: a quickselect with a median-of-three pivot and a
 * three-way partition, so runs of equal elements cost nothing extra,
 * falling back to a heapsort of the remaining range once it has gone
 * 2 log2 n levels deep, which caps the worst case at O(n log n). O(n)
 * comparisons on average, O(1) extra space. The two sides of `k` are
 * left in no particular order, and nothing is stable.
 *
 * `k` must be an integer with 0 <= k < values.length, or it throws
 * RangeError — an empty array has no k-th element. A NaN leaves the
 * result unspecified: `<` gives it no place, and only sort() assigns one.
 *
 *   const median = nthElement(times, times.length >> 1);
 *
 * See docs/modules/collections.md.
 */
export function nthElement<T>(values: T[] & Ordered[], k: number): T;
export function nthElement<T>(values: T[], k: number): T {
  if (!Number.isInteger(k) || k < 0 || k >= values.length) {
    throw new RangeError(
      `morfo.nthElement: k must be an index of values, 0 <= k < ${values.length}, got ${k}`,
    );
  }
  introselect(values, k, 2 * Math.floor(Math.log2(values.length)));
  return values[k];
}

/**
 * The selection itself, with the depth budget as a parameter so a test
 * can exhaust it. Not part of the public surface.
 */
export function introselect<T>(values: T[], k: number, depth: number): void {
  let lo = 0;
  let hi = values.length - 1;
  while (lo < hi) {
    if (depth-- <= 0) {
      heapSort(values, lo, hi);
      return;
    }
    const pivot = medianOfThree(
      values[lo],
      values[lo + Math.floor((hi - lo) / 2)],
      values[hi],
    );

    // [lo, lt) < pivot, [lt, i) == pivot, (gt, hi] > pivot. The pivot is
    // one of the elements, and equal to itself, so the middle band is
    // never empty and every round shrinks the range.
    let lt = lo;
    let gt = hi;
    let i = lo;
    while (i <= gt) {
      const value = values[i];
      if (value < pivot) {
        values[i++] = values[lt];
        values[lt++] = value;
      } else if (pivot < value) {
        values[i] = values[gt];
        values[gt--] = value;
      } else {
        i++;
      }
    }

    if (k < lt) {
      hi = lt - 1;
    } else if (k > gt) {
      lo = gt + 1;
    } else {
      return;
    }
  }
}

function medianOfThree<T>(a: T, b: T, c: T): T {
  if (b < a) [a, b] = [b, a];
  if (c < b) {
    b = c;
    if (b < a) b = a;
  }
  return b;
}

function heapSort<T>(values: T[], lo: number, hi: number): void {
  const n = hi - lo + 1;
  for (let root = Math.floor(n / 2) - 1; root >= 0; root--) {
    siftDown(values, lo, root, n);
  }
  for (let end = n - 1; end > 0; end--) {
    const top = values[lo];
    values[lo] = values[lo + end];
    values[lo + end] = top;
    siftDown(values, lo, 0, end);
  }
}

function siftDown<T>(values: T[], lo: number, root: number, n: number): void {
  for (;;) {
    let child = 2 * root + 1;
    if (child >= n) return;
    if (child + 1 < n && values[lo + child] < values[lo + child + 1]) {
      child++;
    }
    if (!(values[lo + root] < values[lo + child])) return;
    const value = values[lo + root];
    values[lo + root] = values[lo + child];
    values[lo + child] = value;
    root = child;
  }
}
