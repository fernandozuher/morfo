import { randomInt } from './random_int.ts';

/**
 * Returns one element of `values`, each position equally likely.
 *
 * The fold is `values[Math.floor(Math.random() * values.length)]` — one
 * dropped floor from reading `values[2.37]`, which is undefined, and an
 * empty array answers undefined while the type says `T`. choice draws
 * the index with randomInt, so it is uniform over the positions, and
 * refuses empty input with a RangeError, so the `T` it returns is one.
 *
 * `values` is never modified. O(1). Randomness is Math.random(), through
 * randomInt: **not** suitable where unpredictability matters.
 *
 *   const greeting = choice(['hi', 'hello', 'hey']);
 *
 * See docs/modules/collections.md.
 */
export function choice<T>(values: readonly T[]): T {
  if (values.length === 0) {
    throw new RangeError('morfo.choice: empty input has no element to choose');
  }
  return values[randomInt(values.length)];
}
