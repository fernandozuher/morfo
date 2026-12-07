/**
 * Yields the runs of `values`: consecutive elements stay in one array
 * while `same(previous, value)` holds for each neighbouring pair.
 * `[1, 1, 2, 3, 3]` with `===` gives [1, 1], [2], [3, 3].
 *
 * TypeScript has no run-splitting, so the corpus writes the loop: a list
 * of runs, the last one looked up, a new run opened when the neighbour
 * differs — ten lines, and the easiest place on the page to drop the
 * final run. Object.groupBy() is the other operation, gathering by key
 * across the whole sequence.
 *
 * The predicate is binary, on two neighbours, as Rust's and C++'s
 * chunk_by take it; a key is the common case and spells
 * `(a, b) => key(a) === key(b)`. It is called n - 1 times, once per
 * neighbouring pair, in order. Runs are yielded lazily, each a fresh
 * array, a run as soon as the element after it starts the next, so a
 * caller that stops early pays for nothing past it. `values` may be any
 * iterable, read once; empty input yields nothing. O(n).
 *
 *   for (const run of chunkBy(temps, (a, b) => b >= a)) println(run);
 *
 * See docs/modules/collections.md.
 */
export function* chunkBy<T>(
  values: Iterable<T>,
  same: (a: T, b: T) => boolean,
): Generator<T[]> {
  let run: T[] | null = null;
  let previous: T;
  for (const value of values) {
    if (run === null) {
      run = [value];
    } else if (same(previous!, value)) {
      run.push(value);
    } else {
      yield run;
      run = [value];
    }
    previous = value;
  }
  if (run !== null) {
    yield run;
  }
}
