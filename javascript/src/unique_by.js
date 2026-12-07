/**
 * Collapses each run of *adjacent* elements of `values` with an equal
 * `key(value)` to its first element, in place, and returns `values`.
 *
 * Adjacent, not distinct: this is C++'s unique and Rust's dedup_by_key,
 * so it deduplicates fully only on input already sorted by that key —
 * sort() first otherwise. The reflex
 * `[...new Map(values.map((v) => [key(v), v])).values()]` is the other
 * operation: it keeps the *last* of each group rather than the first,
 * allocates a map and an array of pairs, and hands back a new array
 * while the caller's own is left as it was.
 *
 * `key` is called once per element. Keys are compared by SameValueZero,
 * as count() and Map do, so NaN keys collapse and 0 and -0 are one key.
 * Empty input comes back unchanged.
 *
 *   uniqueBy(sort(entries), (e) => e.id);
 *
 * See docs/modules/collections.md.
 */
export function uniqueBy(values, key) {
  if (values.length === 0) {
    return values;
  }

  let write = 1;
  let previous = key(values[0]);
  for (let read = 1; read < values.length; read++) {
    const current = key(values[read]);
    // SameValueZero: `===` covers 0/-0, the second test covers NaN.
    const same =
      current === previous || (current !== current && previous !== previous);
    if (!same) {
      values[write] = values[read];
      write++;
      previous = current;
    }
  }
  values.length = write;
  return values;
}
