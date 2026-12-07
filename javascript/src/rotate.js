/**
 * Moves the first `k` elements of `values` to the back, in place, and
 * returns `values`. A negative `k` rotates the other way.
 *
 * The JavaScript spelling is `values.push(...values.splice(0, k))`,
 * which spreads the moved elements through an argument list: past
 * roughly 10^5 of them it is not a slow rotation but a RangeError, the
 * same stack limit Math.max(...values) hits. It also allocates the
 * spliced array. rotate() is the three-reversal rotation — O(n) time,
 * O(1) space, no argument list involved.
 *
 * Positive `k` rotates left: rotate([1, 2, 3, 4], 1) is [2, 3, 4, 1].
 * `k` is reduced modulo the length, negatives included, so any integer
 * is in range; a non-integer `k` is a RangeError rather than a silently
 * mangled array. Empty input comes back unchanged.
 *
 *   rotate(queue, 1);
 *   rotate(window, -shift);
 *
 * See docs/modules/collections.md.
 */
export function rotate(values, k) {
  if (!Number.isInteger(k)) {
    throw new RangeError('morfo.rotate: k must be an integer');
  }

  const n = values.length;
  if (n === 0) {
    return values;
  }

  let shift = k % n;
  if (shift < 0) {
    shift += n;
  }
  if (shift === 0) {
    return values;
  }

  reverseRange(values, 0, shift - 1);
  reverseRange(values, shift, n - 1);
  reverseRange(values, 0, n - 1);
  return values;
}

function reverseRange(values, from, to) {
  while (from < to) {
    const swap = values[from];
    values[from] = values[to];
    values[to] = swap;
    from++;
    to--;
  }
}
