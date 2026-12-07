/**
 * Yields consecutive blocks of `n` elements of `values`, the last one
 * short where the length does not divide.
 *
 * The fold is a `for (let i = 0; i < values.length; i += n)` loop with a
 * slice inside it, rewritten wherever a batch is needed, and its usual
 * bug is a step of 1 with a width of n — which is windows(), a different
 * operation that happens to look right on the first block.
 *
 * Each block is a fresh array, so collecting them is safe, and blocks
 * are produced lazily: a caller that stops early pays for nothing past
 * the block it stopped on. `n` is checked when chunk() is called, not at
 * the first next(), so a bad size fails where the mistake is.
 *
 * `n` below 1 is a RangeError. An `n` larger than the length yields one
 * short block; empty input yields nothing.
 *
 *   for (const batch of chunk(ids, 100)) send(batch);
 *
 * See docs/modules/collections.md.
 */
export function chunk(values, n) {
  if (!Number.isInteger(n) || n < 1) {
    throw new RangeError('morfo.chunk: n must be a positive integer');
  }
  return chunksOf(values, n);
}

function* chunksOf(values, n) {
  for (let i = 0; i < values.length; i += n) {
    yield values.slice(i, i + n);
  }
}
