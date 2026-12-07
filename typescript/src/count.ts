/**
 * Returns how many values in `values` equal `target`.
 *
 * Prefer it over counter() when only one value's frequency is wanted: it
 * builds no map, so the extra space is O(1). It also consumes `values`
 * once, so it works on generators, and never materializes the
 * intermediate array that `[...values].filter(v => v === target).length`
 * would.
 *
 * Equality is SameValueZero — the same rule Map keys use, so counting
 * agrees with counter(): NaN equals NaN, and 0 and -0 are one value.
 *
 *   const tallest = Math.max(...candles);
 *   const n = count(candles, tallest);
 *
 * See docs/modules/collections.md.
 */
export function count<T>(values: Iterable<T>, target: T): number {
  let total = 0;
  for (const value of values) {
    // SameValueZero: `===` covers 0/-0, the second test covers NaN.
    if (value === target || (value !== value && target !== target)) {
      total++;
    }
  }
  return total;
}
