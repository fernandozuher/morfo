/**
 * Returns the index where `sub` first occurs inside `values` as a
 * contiguous run, or -1 when it does not occur — the answer indexOf()
 * already gives for a string.
 *
 * TypeScript has indexOf() for one element and includes() for one
 * element, and nothing at all for a run of them: the fold is
 * `values.findIndex((_, i) => sub.every((s, j) => values[i + j] === s))`,
 * which reads as a puzzle and walks past the last legal start.
 *
 * An empty `sub` is found at 0, matching every host's substring search,
 * and a `sub` longer than `values` is never found. Elements are compared
 * with `===`. The scan is naive — O(n*m) comparisons worst case, no
 * preprocessing and no allocation.
 *
 *   const at = search(readings, [0, 0, 0]);
 *
 * See docs/modules/search.md.
 */
export function search<T>(values: readonly T[], sub: readonly T[]): number {
  const n = values.length;
  const m = sub.length;

  if (m === 0) {
    return 0;
  }

  for (let i = 0; i + m <= n; i++) {
    let j = 0;
    while (j < m && values[i + j] === sub[j]) {
      j++;
    }
    if (j === m) {
      return i;
    }
  }

  return -1;
}
