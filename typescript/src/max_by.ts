import type { Ordered } from './ordered.ts';

/**
 * Returns the element of `values` with the largest key.
 *
 * The corpus fold is `values.reduce((a, b) => key(a) > key(b) ? a : b)`,
 * which calls `key` twice per step rather than keeping the running best's
 * key, and which throws TypeError on an empty array instead of reporting
 * one. maxBy calls `key` once per element and consumes `values` once, so
 * generators work.
 *
 * Ties go to the **first** maximum, so maxBy is stable over equal keys.
 * Keys are compared with `>`. Empty input has no maximum: it throws
 * RangeError, as max() already does in this module.
 *
 *   const longest = maxBy(words, (w) => w.length);
 *
 * See docs/modules/math.md.
 */
export function maxBy<T, K extends Ordered>(
  values: Iterable<T>,
  key: (value: T) => K,
): T {
  let best: T;
  let bestKey: K;
  let empty = true;

  for (const value of values) {
    const current = key(value);
    if (empty || current > bestKey!) {
      best = value;
      bestKey = current;
      empty = false;
    }
  }

  if (empty) {
    throw new RangeError('morfo.maxBy: empty input has no maximum');
  }

  return best!;
}
