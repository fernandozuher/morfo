import type { Ordered } from './ordered.ts';

/**
 * Merges two sequences already sorted ascending into one sorted array,
 * in one linear pass, without sorting again.
 *
 * TypeScript has no merge, so the corpus writes
 * `a.concat(b).sort((x, y) => x - y)` — O((n + m) log (n + m)) for a
 * linear job, and one forgotten comparator away from sorting numbers as
 * text: `[1, 10].concat([2]).sort()` is [1, 10, 2]. merge compares with
 * `<` and never calls Array#sort.
 *
 * Stable: of two equal elements, the one from `a` comes first, as
 * std::merge has it — an element of `b` is taken only when it is
 * strictly less than the next of `a`. Both arguments may be any
 * iterable, each read once, and neither is modified. Input that is not
 * sorted gives an unspecified order of the same elements, never a crash.
 * O(n + m) comparisons, and O(n + m) space for the result.
 *
 *   const all = merge(morning, evening);
 *
 * See docs/modules/collections.md.
 */
export function merge<T>(
  a: Iterable<T> & Iterable<Ordered>,
  b: Iterable<T> & Iterable<Ordered>,
): T[];
export function merge<T>(a: Iterable<T>, b: Iterable<T>): T[] {
  const merged: T[] = [];
  const fromA = a[Symbol.iterator]();
  const fromB = b[Symbol.iterator]();
  let x = fromA.next();
  let y = fromB.next();

  while (!x.done && !y.done) {
    if (y.value < x.value) {
      merged.push(y.value);
      y = fromB.next();
    } else {
      merged.push(x.value);
      x = fromA.next();
    }
  }
  for (; !x.done; x = fromA.next()) {
    merged.push(x.value);
  }
  for (; !y.done; y = fromB.next()) {
    merged.push(y.value);
  }
  return merged;
}
