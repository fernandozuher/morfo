/**
 * Yields every unordered selection of `r` elements of `values`, in the
 * lexicographic order of their positions.
 *
 * JavaScript ships nothing here — no itertools, no Array#combination —
 * so this is written from scratch each time, usually as a recursion that
 * pushes and pops one shared array and then yields it. That version
 * makes `[...combinations(values, 2)]` an array of N references to the
 * same, last, selection. Each item here is a fresh array, which is what
 * lets the result be collected, sorted or kept.
 *
 * Selections are by position, not by value: a repeated element yields
 * repeated selections, exactly as itertools does, and the input is never
 * sorted or copied. Lazy — there are C(n, r) of them, and materializing
 * them is what the caller is usually trying to avoid.
 *
 * `r` of 0 yields one empty selection; an `r` above the length yields
 * nothing, which is not an error. A negative or non-integer `r` is a
 * RangeError, raised at the call rather than at the first next().
 *
 *   for (const pair of combinations(points, 2)) best = Math.min(best, dist(pair));
 *
 * See docs/modules/combinatorics.md.
 */
export function combinations(values, r) {
  if (!Number.isInteger(r) || r < 0) {
    throw new RangeError(
      'morfo.combinations: r must be a non-negative integer',
    );
  }
  return combinationsOf(values, r);
}

function* combinationsOf(values, r) {
  const n = values.length;
  if (r > n) {
    return;
  }

  const indices = Array.from({ length: r }, (_, i) => i);
  for (;;) {
    yield indices.map((i) => values[i]);

    // Rightmost position that can still be advanced.
    let i = r - 1;
    while (i >= 0 && indices[i] === i + n - r) {
      i--;
    }
    if (i < 0) {
      return;
    }
    indices[i]++;
    for (let j = i + 1; j < r; j++) {
      indices[j] = indices[j - 1] + 1;
    }
  }
}
