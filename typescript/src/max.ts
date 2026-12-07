/**
 * Returns the largest value in `values`.
 *
 * Prefer it over `Math.max(...values)`, which passes every element as a
 * call argument and throws RangeError once the input outgrows the stack
 * — at 2*10^5 elements on Node 24, well inside contest input sizes.
 * max() loops instead, so any length works, and consumes `values` once,
 * so generators work too.
 *
 * Each step is Math.max, so a NaN anywhere propagates. Empty input has
 * no maximum: it throws RangeError rather than returning Math.max()'s
 * -Infinity sentinel.
 *
 *   const tallest = max(candles);
 *
 * See docs/modules/math.md.
 */
export function max(values: Iterable<number>): number {
  let acc = 0;
  let empty = true;
  for (const value of values) {
    acc = empty ? value : Math.max(acc, value);
    empty = false;
  }
  if (empty) {
    throw new RangeError('morfo.max: empty input has no maximum');
  }
  return acc;
}
