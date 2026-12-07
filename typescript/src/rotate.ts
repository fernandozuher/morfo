/**
 * Moves the first `k` elements of `values` to the back, in place, and
 * returns the same array. A negative `k` rotates the other way.
 *
 * The TypeScript fold is `values.push(...values.splice(0, k))`, which
 * spreads the moved elements through the argument list: on a large array
 * that is a RangeError from the call stack, and it reads as a trick
 * rather than an operation. rotate is the three-reversal rotation, so it
 * allocates nothing and works at any length.
 *
 * Positive `k` rotates left — rotate([1, 2, 3, 4], 1) is [2, 3, 4, 1].
 * `k` is taken modulo the length, negatives included, so any integer is
 * in range; a fractional `k` is not a rotation and throws RangeError.
 * Empty input comes back unchanged.
 *
 *   rotate(queue, 1);
 *   rotate(queue, -3);
 *
 * See docs/modules/collections.md.
 */
export function rotate<T>(values: T[], k: number): T[] {
  if (!Number.isInteger(k)) {
    throw new RangeError(`morfo.rotate: k must be an integer, got ${k}`);
  }

  const n = values.length;
  if (n === 0) {
    return values;
  }

  const shift = ((k % n) + n) % n;
  if (shift === 0) {
    return values;
  }

  reverseRange(values, 0, shift - 1);
  reverseRange(values, shift, n - 1);
  reverseRange(values, 0, n - 1);
  return values;
}

function reverseRange<T>(values: T[], from: number, to: number): void {
  while (from < to) {
    const held = values[from];
    values[from] = values[to];
    values[to] = held;
    from++;
    to--;
  }
}
