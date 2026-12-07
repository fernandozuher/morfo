import { randomInt } from './random_int.js';

/**
 * Returns one element of `values`, each position equally likely.
 *
 * The fold is `values[Math.floor(Math.random() * values.length)]` — one
 * dropped floor from reading `values[2.37]`, which is undefined, and an
 * empty array answers undefined rather than failing. choice() draws the
 * index with randomInt(), so it is uniform over the positions, and
 * refuses empty input with a RangeError.
 *
 * `values` is anything with a length and indexed elements — an array, a
 * typed array, a string (one UTF-16 unit) — and is never modified. O(1).
 * Randomness is Math.random(), through randomInt(): **not** suitable
 * where unpredictability matters.
 *
 *   const greeting = choice(['hi', 'hello', 'hey']);
 *
 * See docs/modules/collections.md.
 */
export function choice(values) {
  if (values.length === 0) {
    throw new RangeError('morfo.choice: empty input has no element to choose');
  }
  return values[randomInt(values.length)];
}
