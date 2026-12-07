/**
 * Pairs `a` and `b` element by element until the **longer** one ends,
 * the shorter side filled with `fill`, as an array of `[x, y]`.
 *
 * JavaScript has no zip at all, and the fold builds it from an index up
 * to the longer length, `Array.from({ length: Math.max(a.length,
 * b.length) }, (_, i) => [a[i] ?? fill, b[i] ?? fill])`, reading past the
 * end of the shorter array on purpose — and the `??` also overwrites a
 * real `null` or `undefined` in the data. zipLongest() pairs what is
 * there and fills only past the end.
 *
 * `fill` defaults to undefined. Both arguments may be any iterable, each
 * read once and never past its end; both empty gives an empty array.
 * The length of the result is the longer of the two, so an infinite
 * iterable never ends. O(max(n, m)).
 *
 *   for (const [mine, theirs] of zipLongest(left, right, '')) diff(mine, theirs);
 *
 * See docs/modules/collections.md.
 */
export function zipLongest(a, b, fill = undefined) {
  const pairs = [];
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
