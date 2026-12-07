/**
 * Collapses adjacent runs of `values` that share a key to the first
 * element of each run, in place, and returns the same array.
 *
 * Adjacent, not distinct: it is a full deduplication on input already
 * sorted by that key, and sort() first otherwise. The TypeScript fold is
 * `[...new Map(values.map((v) => [key(v), v])).values()]`, which is a
 * different operation with three surprises — it keeps the *last* of each
 * group, allocates a map and an array of pairs, and hands back a new
 * array while the caller's own is left as it was.
 *
 * `key` is called once per element. Keys are compared by SameValueZero,
 * as count() and Map do, so NaN keys collapse and 0 and -0 are one key.
 * Empty input comes back unchanged.
 *
 *   uniqueBy(sort(readings), (r) => Math.trunc(r));
 *
 * See docs/modules/collections.md.
 */
export function uniqueBy<T, K>(values: T[], key: (value: T) => K): T[] {
  let write = 0;
  let previousKey: K;

  for (let read = 0; read < values.length; read++) {
    const current = key(values[read]);
    // SameValueZero: `===` covers 0/-0, the second test covers NaN.
    const same =
      write !== 0 &&
      (current === previousKey! ||
        (current !== current && previousKey! !== previousKey!));
    if (!same) {
      values[write] = values[read];
      previousKey = current;
      write++;
    }
  }

  values.length = write;
  return values;
}
