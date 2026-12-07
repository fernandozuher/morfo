/**
 * Returns the elements of `values` satisfying `predicate` and the rest,
 * as a [kept, rest] pair, keeping each group in the input's own order.
 *
 * TypeScript has filter() and nothing for its complement, so the fold is
 * `[values.filter(p), values.filter((v) => !p(v))]`: two passes, the
 * predicate called twice per element, and a source that can only be an
 * array. partition makes one pass, calls `predicate` exactly once per
 * element, and consumes `values` once, so generators work.
 *
 * Both groups are stable. Empty input gives two empty groups.
 *
 *   const [passed, failed] = partition(scores, (s) => s >= 60);
 *
 * See docs/modules/collections.md.
 */
export function partition<T>(
  values: Iterable<T>,
  predicate: (value: T) => boolean,
): [T[], T[]] {
  const kept: T[] = [];
  const rest: T[] = [];

  for (const value of values) {
    if (predicate(value)) {
      kept.push(value);
    } else {
      rest.push(value);
    }
  }

  return [kept, rest];
}
