/**
 * Returns a frequency map of the values in `values`.
 *
 * Reads no input of its own — compose it with read()/readLn():
 *
 *   const freq = counter(readLn(Number));
 *
 * See docs/modules/collections.md.
 */
export function counter<T>(values: Iterable<T>): Map<T, number> {
  const counts = new Map<T, number>();
  for (const v of values) {
    counts.set(v, (counts.get(v) ?? 0) + 1);
  }
  return counts;
}
