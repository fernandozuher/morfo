/**
 * Yields the longest leading run of `values` satisfying `predicate`,
 * lazily.
 *
 * The JavaScript fold is `values.slice(0, values.findIndex((v) =>
 * !pred(v)))`, which is wrong twice over: findIndex returns -1 when
 * every element passes, and slice(0, -1) then quietly drops the last
 * one; and even when it is right it copies the prefix out of an array it
 * has already scanned. takeWhile() yields instead, so nothing is copied,
 * the predicate is never called past the first failure, and an infinite
 * source works.
 *
 * Consumes `values` once, so generators work. Empty input yields
 * nothing. With dropWhile(), the two cover the sequence.
 *
 *   const header = [...takeWhile(lines, (l) => l !== '')];
 *
 * See docs/modules/collections.md.
 */
export function* takeWhile(values, predicate) {
  for (const value of values) {
    if (!predicate(value)) {
      return;
    }
    yield value;
  }
}
