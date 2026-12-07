/**
 * Puts `values` into a uniformly random order in place, and returns
 * `values`.
 *
 * JavaScript has no shuffle, and the one everybody reaches for first,
 * `values.sort(() => Math.random() - 0.5)`, is not a shuffle at all: the
 * comparator is inconsistent, so the result depends on the engine's sort
 * and is measurably biased — elements tend to stay near where they
 * started. The next one written by hand walks front to back drawing an
 * index from the whole array, which is the classic wrong Fisher-Yates
 * and is biased too. This is the back-to-front form, where element `i`
 * draws only from the part not yet placed.
 *
 * Randomness is Math.random(): fine for sampling and for shuffling test
 * input, and **not** suitable where unpredictability matters. Empty and
 * single-element input come back unchanged.
 *
 *   shuffle(deck);
 *
 * See docs/modules/collections.md.
 */
export function shuffle(values) {
  for (let i = values.length - 1; i > 0; i--) {
    const j = Math.floor(Math.random() * (i + 1));
    const swap = values[i];
    values[i] = values[j];
    values[j] = swap;
  }
  return values;
}
