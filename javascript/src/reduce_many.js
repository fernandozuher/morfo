/**
 * Runs every fold over `values` in one pass, returning their results
 * positionally. Folds are given as alternating operation and seed
 * arguments:
 *
 *   const [sum, biggest, joined] = reduceMany(
 *     readLn(Number),
 *     (a, v) => a + v, 0,
 *     Math.max, -Infinity,
 *     (a, v) => a + v, '',
 *   );
 *
 * Consumes `values` once, so it works on generators. Empty input returns
 * the seeds. See docs/modules/collections.md.
 */
export function reduceMany(values, ...folds) {
  if (folds.length % 2 !== 0) {
    throw new TypeError(
      'morfo.reduceMany: expected alternating operation and seed arguments',
    );
  }

  const operations = folds.filter((_, i) => i % 2 === 0);
  const accumulators = folds.filter((_, i) => i % 2 === 1);

  for (const value of values) {
    for (let i = 0; i < operations.length; i++) {
      accumulators[i] = operations[i](accumulators[i], value);
    }
  }

  return accumulators;
}
