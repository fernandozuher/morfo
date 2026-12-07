/**
 * Splits `values` into the elements satisfying `predicate` and the rest,
 * returning them as `[kept, rest]`.
 *
 * The reflex is `[values.filter(pred), values.filter((v) => !pred(v))]`,
 * which walks the input twice and calls the predicate twice per element
 * — visibly wrong when the predicate is expensive, and quietly wrong
 * when it is not pure. It also cannot be run over a generator at all,
 * the second pass finding it already consumed.
 *
 * Both groups keep the input's own order, and the predicate is called
 * exactly once per element. Consumes `values` once, so generators work.
 * Empty input gives two empty arrays.
 *
 *   const [passed, failed] = partition(submissions, (s) => s.score >= 60);
 *
 * See docs/modules/collections.md.
 */
export function partition(values, predicate) {
  const kept = [];
  const rest = [];
  for (const value of values) {
    if (predicate(value)) {
      kept.push(value);
    } else {
      rest.push(value);
    }
  }
  return [kept, rest];
}
