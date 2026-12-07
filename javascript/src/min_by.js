/**
 * Returns the element of `values` with the smallest `key(value)`.
 *
 * The mirror of maxBy(), and there for the same reason: the reduce fold
 * recomputes the running best's key on every step, and empty input comes
 * out of reduce as a TypeError about an initial value rather than as a
 * word about the input. `key` is called exactly once per element here.
 *
 * A key function, not a comparator: what to compare by, not how.
 *
 * Keys are compared with `<`, so the **first** minimum wins a tie and
 * the choice is stable. Empty input has no minimum: it throws
 * RangeError, as max() and min() do.
 *
 *   const nearest = minBy(stops, (s) => Math.abs(s.at - now));
 *
 * See docs/modules/math.md.
 */
export function minBy(values, key) {
  let best;
  let bestKey;
  let empty = true;
  for (const value of values) {
    const candidate = key(value);
    if (empty || candidate < bestKey) {
      best = value;
      bestKey = candidate;
      empty = false;
    }
  }
  if (empty) {
    throw new RangeError('morfo.minBy: empty input has no minimum');
  }
  return best;
}
