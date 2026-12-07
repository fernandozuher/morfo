/**
 * Returns the index where `sub` first occurs inside `values` as a
 * contiguous run, or -1.
 *
 * The array counterpart of String.prototype.indexOf, which JavaScript
 * gives to strings and to nothing else: over arrays the reflex is
 * `values.join()` and a substring search, which is wrong the moment an
 * element's text contains the separator, or a nested loop with two
 * indices to get right at every call site.
 *
 * Elements are compared with `===`, as count() and indexOf do, so NaN
 * never matches. An empty `sub` is found at 0, matching every host's
 * substring search; a `sub` longer than `values` is never found. A plain
 * scan, O(n*m) worst case with no preprocessing and no allocation.
 *
 *   const at = search(readings, [0, 0, 0]);
 *
 * See docs/modules/search.md.
 */
export function search(values, sub) {
  const n = values.length;
  const m = sub.length;
  if (m === 0) {
    return 0;
  }
  outer: for (let i = 0; i + m <= n; i++) {
    for (let j = 0; j < m; j++) {
      if (values[i + j] !== sub[j]) {
        continue outer;
      }
    }
    return i;
  }
  return -1;
}
