/**
 * Pairs `a` and `b` element by element until the **longer** one ends,
 * the shorter side filled with `fill`, as an array of `[x, y]`.
 *
 * TypeScript has no zip at all, and the fold builds it from an index up
 * to the longer length, `Array.from({ length: Math.max(a.length,
 * b.length) }, (_, i) => [a[i] ?? fill, b[i] ?? fill])`, reading past the
 * end of the shorter array on purpose — and the `??` also overwrites a
 * real `null` or `undefined` in the data. zipLongest pairs what is there
 * and fills only past the end.
 *
 * One `T` for both sides and the fill. Without a fill the shorter side
 * is filled with undefined, and the pairs are typed `[T | undefined,
 * T | undefined]` to say so. Both arguments may be any iterable, each
 * read once and never past its end; both empty gives an empty array.
 * The length of the result is the longer of the two, so an infinite
 * iterable never ends. O(max(n, m)).
 *
 *   for (const [mine, theirs] of zipLongest(left, right, '')) diff(mine, theirs);
 *
 * See docs/modules/collections.md.
 */
export function zipLongest<T>(
  a: Iterable<T>,
  b: Iterable<T>,
): [T | undefined, T | undefined][];
export function zipLongest<T>(
  a: Iterable<T>,
  b: Iterable<T>,
  fill: T,
): [T, T][];
export function zipLongest<T>(
  a: Iterable<T>,
  b: Iterable<T>,
  fill?: T,
): [T | undefined, T | undefined][] {
  const pairs: [T | undefined, T | undefined][] = [];
  const fromA = a[Symbol.iterator]();
  const fromB = b[Symbol.iterator]();
  let x = fromA.next();
  let y = fromB.next();

  while (!x.done || !y.done) {
    pairs.push([x.done ? fill : x.value, y.done ? fill : y.value]);
    if (!x.done) x = fromA.next();
    if (!y.done) y = fromB.next();
  }
  return pairs;
}
