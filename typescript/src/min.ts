/**
 * Returns the smallest value in `values`.
 *
 * Prefer it over `Math.min(...values)`, which passes every element as a
 * call argument and throws RangeError once the input outgrows the stack
 * — at 2*10^5 elements on Node 24, well inside contest input sizes.
 * min() loops instead, so any length works, and consumes `values` once,
 * so generators work too.
 *
 * Each step is Math.min, so a NaN anywhere propagates. Empty input has
 * no minimum: it throws RangeError rather than returning Math.min()'s
 * Infinity sentinel.
 *
 *   const narrowest = min(widths);
 *
 * See docs/modules/math.md.
 */
export function min(values: Iterable<number>): number {
  let acc = 0;
  let empty = true;
  for (const value of values) {
    acc = empty ? value : Math.min(acc, value);
    empty = false;
  }
  if (empty) {
    throw new RangeError('morfo.min: empty input has no minimum');
  }
  return acc;
}
