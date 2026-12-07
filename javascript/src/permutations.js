/**
 * Yields every ordered selection of `r` elements of `values`, in the
 * lexicographic order of their positions. `r` defaults to the length —
 * every full ordering.
 *
 * As with combinations(), JavaScript has nothing, and the hand-written
 * version yields one reused buffer, so collecting the result gives N
 * copies of the last permutation. Each item here is a fresh array. It is
 * also lazy, which matters more here than anywhere: there are n! full
 * orderings, and a caller looking for the first that satisfies something
 * should not pay for the rest.
 *
 * Selections are by position, not by value: a repeated element yields
 * repeated permutations, exactly as itertools does, and the input is
 * never sorted or copied — nextPermutation() is the one that walks
 * distinct arrangements instead.
 *
 * `r` of 0 yields one empty selection; an `r` above the length yields
 * nothing, which is not an error. A negative or non-integer `r` is a
 * RangeError, raised at the call rather than at the first next().
 *
 *   for (const order of permutations(cities)) best = Math.min(best, cost(order));
 *
 * See docs/modules/combinatorics.md.
 */
export function permutations(values, r = values.length) {
  if (!Number.isInteger(r) || r < 0) {
    throw new RangeError(
      'morfo.permutations: r must be a non-negative integer',
    );
  }
  return permutationsOf(values, r);
}

function* permutationsOf(values, r) {
  const n = values.length;
  if (r > n) {
    return;
  }

  const indices = Array.from({ length: n }, (_, i) => i);
  const cycles = Array.from({ length: r }, (_, i) => n - i);
  yield indices.slice(0, r).map((i) => values[i]);

  while (n > 0) {
    let advanced = false;
    for (let i = r - 1; i >= 0; i--) {
      cycles[i]--;
      if (cycles[i] === 0) {
        // Rotate indices[i..] one place left; position i is exhausted.
        const head = indices[i];
        for (let j = i; j < n - 1; j++) {
          indices[j] = indices[j + 1];
        }
        indices[n - 1] = head;
        cycles[i] = n - i;
      } else {
        const j = cycles[i];
        const swap = indices[i];
        indices[i] = indices[n - j];
        indices[n - j] = swap;
        yield indices.slice(0, r).map((k) => values[k]);
        advanced = true;
        break;
      }
    }
    if (!advanced) {
      return;
    }
  }
}
