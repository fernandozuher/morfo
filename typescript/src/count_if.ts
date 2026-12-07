/**
 * Returns how many values in `values` satisfy `predicate`.
 *
 * The predicate counterpart to count(). Prefer it over
 * `values.filter(predicate).length`, which materializes an intermediate
 * array only to read its length — countIf makes one pass and allocates
 * nothing, so it also works on generators.
 *
 *   const onTime = countIf(arrivalTimes, (t) => t <= 0);
 *
 * See docs/modules/collections.md.
 */
export function countIf<T>(
  values: Iterable<T>,
  predicate: (value: T) => boolean,
): number {
  let total = 0;
  for (const value of values) {
    if (predicate(value)) {
      total++;
    }
  }
  return total;
}
