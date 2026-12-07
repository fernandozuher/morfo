/**
 * Yields everything after the longest leading run of `values` satisfying
 * `predicate`, lazily — the first element that fails included.
 *
 * The complement of takeWhile(), and it qualifies for the same reason:
 * TypeScript's fold is findIndex() plus slice(), which copies the whole
 * tail and cannot read a generator. dropWhile is a generator, so it
 * copies nothing, and it stops asking: `predicate` is called once per
 * element up to and including the first failure and never after, which
 * is what separates it from filter().
 *
 * Empty input yields nothing.
 *
 *   const body = [...dropWhile(lines, (l) => l.startsWith('#'))];
 *
 * See docs/modules/collections.md.
 */
export function* dropWhile<T>(
  values: Iterable<T>,
  predicate: (value: T) => boolean,
): Generator<T> {
  let dropping = true;

  for (const value of values) {
    if (dropping) {
      if (predicate(value)) {
        continue;
      }
      dropping = false;
    }
    yield value;
  }
}
