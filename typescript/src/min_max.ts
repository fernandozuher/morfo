import type { Ordered } from './ordered.ts';

/**
 * Returns the smallest and the largest element of `values` together, as a
 * `[min, max]` tuple, in one pass.
 *
 * The fold TypeScript offers is `[Math.min(...values), Math.max(...values)]`,
 * which walks the input twice — so a generator comes back empty the second
 * time — and passes every element as a call argument, which throws
 * RangeError once the input outgrows the stack, around 10^5 elements.
 * minMax loops once over any iterable.
 *
 * Elements are compared with `<`, so strings and bigints work as they do
 * under that operator. Ties go to the **first** of the equal smallest and
 * the **first** of the equal largest. A NaN is both answers from any
 * position, as it is for Math.min and Math.max and for min() and max()
 * here: `<` alone would keep it only where it came first. Empty input has
 * neither: it throws RangeError, as max() and min() do.
 *
 *   const [lo, hi] = minMax(scores);
 *
 * See docs/modules/math.md.
 */
export function minMax<T>(values: Iterable<T> & Iterable<Ordered>): [T, T];
export function minMax<T>(values: Iterable<T>): [T, T] {
  let lo: T;
  let hi: T;
  let empty = true;

  for (const value of values) {
    if (empty) {
      lo = value;
      hi = value;
      empty = false;
    } else if (Number.isNaN(value)) {
      // It overtakes both and, nothing being less or greater than a NaN,
      // stays there. Number.isNaN is false of a string and of a bigint.
      lo = value;
      hi = value;
    } else if (value < lo!) {
      lo = value;
    } else if (hi! < value) {
      hi = value;
    }
  }

  if (empty) {
    throw new RangeError('morfo.minMax: empty input has no minimum or maximum');
  }

  return [lo!, hi!];
}
