/**
 * Returns the element of `values` with the largest `key(value)`.
 *
 * JavaScript has sort's comparator and no keyed max, so the fold is
 * `values.reduce((a, b) => (key(a) > key(b) ? a : b))`, which computes
 * the running best's key again at every step — n extra calls, and n
 * extra calls to whatever the key does — and throws a bare TypeError out
 * of reduce on empty input rather than saying what was empty. maxBy()
 * keeps the winning key beside the winner, so `key` is called exactly
 * once per element.
 *
 * A key function, not a comparator: the argument is what to compare by,
 * not how, which is the half of Array#sort readers get wrong.
 *
 * Keys are compared with `>`, so the **first** maximum wins a tie and
 * the choice is stable. Empty input has no maximum: it throws
 * RangeError, as max() and min() do.
 *
 *   const longest = maxBy(words, (w) => w.length);
 *
 * See docs/modules/math.md.
 */
export function maxBy(values, key) {
  let best;
  let bestKey;
  let empty = true;
  for (const value of values) {
    const candidate = key(value);
    if (empty || candidate > bestKey) {
      best = value;
      bestKey = candidate;
      empty = false;
    }
  }
  if (empty) {
    throw new RangeError('morfo.maxBy: empty input has no maximum');
  }
  return best;
}
