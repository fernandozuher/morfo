/**
 * Yields the longest leading run of `values` satisfying `predicate`,
 * lazily.
 *
 * TypeScript's fold is findIndex() plus slice(): it copies the whole
 * prefix, evaluates the predicate over elements it is about to throw
 * away, and cannot read a generator. takeWhile is a generator itself, so
 * an infinite source works, nothing is copied, and `predicate` is called
 * once per element up to and including the first failure and never
 * after.
 *
 * Together with dropWhile(), the two cover the input: takeWhile ++
 * dropWhile is the sequence. Empty input yields nothing.
 *
 *   const header = [...takeWhile(lines, (l) => l !== '')];
 *
 * See docs/modules/collections.md.
 */
export function* takeWhile<T>(
  values: Iterable<T>,
  predicate: (value: T) => boolean,
): Generator<T> {
  for (const value of values) {
    if (!predicate(value)) {
      return;
    }
    yield value;
  }
}
