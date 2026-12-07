/**
 * Yields every unordered selection of `r` elements of `values`, lazily,
 * as a fresh array each.
 *
 * TypeScript ships nothing here — combinations is the widest gap in the
 * corpus, and the fold is a recursive helper written from scratch at
 * every call site, usually eagerly and usually reusing one buffer, which
 * makes `[...combinations(v, 2)]` C(n, r) copies of the last selection.
 * Each selection here is a new array, so collecting them is safe.
 *
 * Selections are by position, not by value: a repeated element yields
 * repeated selections, exactly as Python's itertools does, and the order
 * is lexicographic in the input's own positions — `values` is never
 * sorted.
 *
 * `r` must be a non-negative integer, checked when combinations is called
 * rather than when it is first iterated. An `r` past the length yields
 * nothing, and r === 0 yields exactly one empty selection.
 *
 *   for (const pair of combinations(players, 2)) println(pair);
 *
 * See docs/modules/combinatorics.md.
 */
export function combinations<T>(
  values: readonly T[],
  r: number,
): Generator<T[]> {
  if (!Number.isInteger(r) || r < 0) {
    throw new RangeError(
      `morfo.combinations: r must be a non-negative integer, got ${r}`,
    );
  }
  return combinationsFrom(values, r);
}

function* combinationsFrom<T>(values: readonly T[], r: number): Generator<T[]> {
  const n = values.length;
  if (r > n) {
    return;
  }

  const chosen = Array.from({ length: r }, (_, i) => i);

  for (;;) {
    yield chosen.map((i) => values[i]);

    // The rightmost position that is not already at its ceiling.
    let i = r - 1;
    while (i >= 0 && chosen[i] === i + n - r) {
      i--;
    }
    if (i < 0) {
      return;
    }

    chosen[i]++;
    for (let j = i + 1; j < r; j++) {
      chosen[j] = chosen[j - 1] + 1;
    }
  }
}
