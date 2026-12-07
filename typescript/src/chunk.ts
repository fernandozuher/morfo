/**
 * Yields consecutive blocks of `n` elements of `values`, lazily, the
 * last one short when the length does not divide.
 *
 * TypeScript has no chunking, so the fold is
 * `Array.from({ length: Math.ceil(v.length / n) }, (_, i) => v.slice(i * n,
 * i * n + n))` — a length computed by hand, an index multiplied back out,
 * and every block materialized before the first is read. chunk is a
 * generator, so a caller that stops early pays for the blocks it took.
 *
 * `n` must be an integer of at least 1, and that is checked when chunk is
 * called rather than when it is first iterated. An `n` past the length
 * yields one short block; empty input yields nothing. Each block is a
 * fresh array, so collecting them is safe.
 *
 *   for (const row of chunk(cells, width)) println(row);
 *
 * See docs/modules/collections.md.
 */
export function chunk<T>(values: readonly T[], n: number): Generator<T[]> {
  if (!Number.isInteger(n) || n < 1) {
    throw new RangeError(
      `morfo.chunk: n must be an integer of at least 1, got ${n}`,
    );
  }
  return chunkFrom(values, n);
}

function* chunkFrom<T>(values: readonly T[], n: number): Generator<T[]> {
  for (let i = 0; i < values.length; i += n) {
    yield values.slice(i, i + n);
  }
}
