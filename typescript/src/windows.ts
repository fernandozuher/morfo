/**
 * Yields every consecutive run of `n` elements of `values`, lazily,
 * sliding by one — so every run has exactly `n` elements and there are
 * `values.length - n + 1` of them.
 *
 * TypeScript has no sliding window, and unlike chunk() it has no
 * neighbouring operation either: the fold is an index loop whose bound is
 * `i <= v.length - n`, which is the off-by-one everybody writes as
 * `i < v.length - n`. windows is a generator, so an early break costs
 * nothing.
 *
 * `n` must be an integer of at least 1, checked when windows is called
 * rather than when it is first iterated. An `n` past the length yields
 * nothing, and so does empty input. Each window is a fresh array, never a
 * view, so writing to one is invisible to the others.
 *
 *   const biggest = max([...windows(prices, 3)].map(sum));
 *
 * See docs/modules/collections.md.
 */
export function windows<T>(values: readonly T[], n: number): Generator<T[]> {
  if (!Number.isInteger(n) || n < 1) {
    throw new RangeError(
      `morfo.windows: n must be an integer of at least 1, got ${n}`,
    );
  }
  return windowsFrom(values, n);
}

function* windowsFrom<T>(values: readonly T[], n: number): Generator<T[]> {
  for (let i = 0; i + n <= values.length; i++) {
    yield values.slice(i, i + n);
  }
}
