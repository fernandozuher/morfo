/**
 * Puts `values` in a uniformly random order, in place, and returns the
 * same array.
 *
 * TypeScript has no shuffle. The one-liner reached for instead is
 * `values.sort(() => Math.random() - 0.5)`, which is not a shuffle at
 * all: the comparator is inconsistent, so the result depends on the
 * engine's sort and is measurably biased. The correct fold is
 * Fisher-Yates, four lines that must be written back to front — the
 * forward version is the classic wrong shuffle.
 *
 * Uniform over permutations, drawing from Math.random(): the host's own
 * generator, which is **not** suitable where unpredictability matters.
 * There is no seed parameter.
 *
 *   println(shuffle(deck));
 *
 * See docs/modules/collections.md.
 */
export function shuffle<T>(values: T[]): T[] {
  for (let i = values.length - 1; i > 0; i--) {
    const j = Math.floor(Math.random() * (i + 1));
    const held = values[i];
    values[i] = values[j];
    values[j] = held;
  }
  return values;
}
