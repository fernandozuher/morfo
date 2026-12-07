import type { Ordered } from './ordered.ts';

/**
 * Returns the element of `values` with the smallest key.
 *
 * The companion of maxBy(), and it qualifies for the same reason: the
 * fold `values.reduce((a, b) => key(a) < key(b) ? a : b)` calls `key`
 * twice per step and throws TypeError on an empty array rather than
 * reporting one. minBy calls `key` once per element and consumes
 * `values` once, so generators work.
 *
 * Ties go to the **first** minimum, so minBy is stable over equal keys.
 * Keys are compared with `<`. Empty input has no minimum: it throws
 * RangeError, as min() already does in this module.
 *
 *   const closest = minBy(points, (p) => Math.abs(p - target));
 *
 * See docs/modules/math.md.
 */
export function minBy<T, K extends Ordered>(
  values: Iterable<T>,
  key: (value: T) => K,
): T {
  let best: T;
  let bestKey: K;
  let empty = true;

  for (const value of values) {
    const current = key(value);
    if (empty || current < bestKey!) {
      best = value;
      bestKey = current;
      empty = false;
    }
  }

  if (empty) {
    throw new RangeError('morfo.minBy: empty input has no minimum');
  }

  return best!;
}
