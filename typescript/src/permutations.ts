/**
 * Yields every ordered selection of `r` elements of `values`, lazily, as
 * a fresh array each. `r` defaults to the whole length — every full
 * ordering.
 *
 * TypeScript ships nothing here, and the hand-written enumerator is
 * recursive, eager, and usually yields one reused buffer, so collecting
 * its results gives n! references to the same array. Each selection here
 * is a new array, and nothing is computed before it is asked for: the
 * count is n!/(n - r)!, and not materializing it is the whole point.
 *
 * Selections are by position, not by value: a repeated element yields
 * repeated selections, exactly as Python's itertools does, and the order
 * is lexicographic in the input's own positions — `values` is never
 * sorted.
 *
 * `r` must be a non-negative integer, checked when permutations is called
 * rather than when it is first iterated. An `r` past the length yields
 * nothing, and r === 0 yields exactly one empty selection.
 *
 *   for (const route of permutations(cities)) println(route);
 *
 * See docs/modules/combinatorics.md.
 */
export function permutations<T>(
  values: readonly T[],
  r: number = values.length,
): Generator<T[]> {
  if (!Number.isInteger(r) || r < 0) {
    throw new RangeError(
      `morfo.permutations: r must be a non-negative integer, got ${r}`,
    );
  }
  return permutationsFrom(values, r);
}

function* permutationsFrom<T>(values: readonly T[], r: number): Generator<T[]> {
  const n = values.length;
  if (r > n) {
    return;
  }

  const order = Array.from({ length: n }, (_, i) => i);
  // How many rotations each position has left before it comes back
  // round; itertools' own bookkeeping, which is what keeps this O(r) per
  // item instead of restarting the enumeration.
  const cycles = Array.from({ length: r }, (_, i) => n - i);

  yield order.slice(0, r).map((i) => values[i]);

  while (n > 0) {
    let advanced = false;

    for (let i = r - 1; i >= 0; i--) {
      cycles[i]--;
      if (cycles[i] === 0) {
        order.push(...order.splice(i, 1));
        cycles[i] = n - i;
        continue;
      }

      const j = n - cycles[i];
      const held = order[i];
      order[i] = order[j];
      order[j] = held;
      yield order.slice(0, r).map((k) => values[k]);
      advanced = true;
      break;
    }

    if (!advanced) {
      return;
    }
  }
}
