/**
 * Yields everything after the longest leading run of `values` satisfying
 * `predicate`, lazily — the first failing element included.
 *
 * The fold is `values.slice(values.findIndex((v) => !pred(v)))`, which
 * answers slice(-1) — the last element alone — when every element passes
 * and the run is the whole array, exactly the case the caller means to
 * come back empty. It also copies the entire tail. dropWhile() yields
 * from the source, allocating nothing, and stops asking the predicate
 * once it has failed once.
 *
 * Consumes `values` once, so generators work. Empty input yields
 * nothing. With takeWhile(), the two cover the sequence.
 *
 *   const body = [...dropWhile(lines, (l) => l.startsWith('#'))];
 *
 * See docs/modules/collections.md.
 */
export function* dropWhile(values, predicate) {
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
