/**
 * Runs every fold over `values` in one pass, returning their results
 * positionally. Folds are given as alternating operation and seed
 * arguments, and each keeps its own accumulator type:
 *
 *   const [sum, biggest, joined] = reduceMany(
 *     readLn(Number),
 *     (a, v) => a + v, 0,
 *     Math.max, -Infinity,
 *     (a: string, v) => a + v, '',
 *   );
 *
 * Consumes `values` once, so it works on generators. Empty input returns
 * the seeds. Two to eight folds. See docs/modules/collections.md.
 */
export function reduceMany<T, A, B>(
  values: Iterable<T>,
  opA: (accumulator: A, value: T) => A,
  seedA: A,
  opB: (accumulator: B, value: T) => B,
  seedB: B,
): [A, B];
export function reduceMany<T, A, B, C>(
  values: Iterable<T>,
  opA: (accumulator: A, value: T) => A,
  seedA: A,
  opB: (accumulator: B, value: T) => B,
  seedB: B,
  opC: (accumulator: C, value: T) => C,
  seedC: C,
): [A, B, C];
export function reduceMany<T, A, B, C, D>(
  values: Iterable<T>,
  opA: (accumulator: A, value: T) => A,
  seedA: A,
  opB: (accumulator: B, value: T) => B,
  seedB: B,
  opC: (accumulator: C, value: T) => C,
  seedC: C,
  opD: (accumulator: D, value: T) => D,
  seedD: D,
): [A, B, C, D];
export function reduceMany<T, A, B, C, D, E>(
  values: Iterable<T>,
  opA: (accumulator: A, value: T) => A,
  seedA: A,
  opB: (accumulator: B, value: T) => B,
  seedB: B,
  opC: (accumulator: C, value: T) => C,
  seedC: C,
  opD: (accumulator: D, value: T) => D,
  seedD: D,
  opE: (accumulator: E, value: T) => E,
  seedE: E,
): [A, B, C, D, E];
export function reduceMany<T, A, B, C, D, E, F>(
  values: Iterable<T>,
  opA: (accumulator: A, value: T) => A,
  seedA: A,
  opB: (accumulator: B, value: T) => B,
  seedB: B,
  opC: (accumulator: C, value: T) => C,
  seedC: C,
  opD: (accumulator: D, value: T) => D,
  seedD: D,
  opE: (accumulator: E, value: T) => E,
  seedE: E,
  opF: (accumulator: F, value: T) => F,
  seedF: F,
): [A, B, C, D, E, F];
export function reduceMany<T, A, B, C, D, E, F, G>(
  values: Iterable<T>,
  opA: (accumulator: A, value: T) => A,
  seedA: A,
  opB: (accumulator: B, value: T) => B,
  seedB: B,
  opC: (accumulator: C, value: T) => C,
  seedC: C,
  opD: (accumulator: D, value: T) => D,
  seedD: D,
  opE: (accumulator: E, value: T) => E,
  seedE: E,
  opF: (accumulator: F, value: T) => F,
  seedF: F,
  opG: (accumulator: G, value: T) => G,
  seedG: G,
): [A, B, C, D, E, F, G];
export function reduceMany<T, A, B, C, D, E, F, G, H>(
  values: Iterable<T>,
  opA: (accumulator: A, value: T) => A,
  seedA: A,
  opB: (accumulator: B, value: T) => B,
  seedB: B,
  opC: (accumulator: C, value: T) => C,
  seedC: C,
  opD: (accumulator: D, value: T) => D,
  seedD: D,
  opE: (accumulator: E, value: T) => E,
  seedE: E,
  opF: (accumulator: F, value: T) => F,
  seedF: F,
  opG: (accumulator: G, value: T) => G,
  seedG: G,
  opH: (accumulator: H, value: T) => H,
  seedH: H,
): [A, B, C, D, E, F, G, H];
export function reduceMany<T>(
  values: Iterable<T>,
  ...folds: unknown[]
): unknown[] {
  if (folds.length % 2 !== 0) {
    throw new TypeError(
      'morfo.reduceMany: expected alternating operation and seed arguments',
    );
  }

  const operations = folds.filter((_, i) => i % 2 === 0) as ((
    a: unknown,
    v: T,
  ) => unknown)[];
  const accumulators = folds.filter((_, i) => i % 2 === 1);

  for (const value of values) {
    for (let i = 0; i < operations.length; i++) {
      accumulators[i] = operations[i](accumulators[i], value);
    }
  }

  return accumulators;
}
