/**
 * Returns the first non-null argument.
 *
 * Pure null-coalescing: zero, empty strings, and false are all valid values.
 * A zero or empty string won't trigger the fallback.
 *
 * @param values - Values to check
 * @returns The first non-null value, or the last argument if all are null
 *
 * @example
 * orIfNullish(null, 0, 10)       // returns 0
 * orIfNullish(null, "", "hi")    // returns ""
 * orIfNullish(null, null, 42)    // returns 42
 */
export function orIfNullish<T extends readonly unknown[]>(
  ...values: T
): T[number] {
  for (const v of values) {
    if (v !== null && v !== undefined) {
      return v;
    }
  }
  return values[values.length - 1];
}
