import { checkInteger } from './check_integer.ts';

/**
 * Folds the least common multiple over `values`, integers TypeScript has
 * no lcm for anywhere in its stdlib.
 *
 * Empty input gives 1, the fold's identity (lcm(1, x) = x), matching
 * Python's math.lcm() with no arguments; any 0 in `values` makes the
 * result 0. The result is never negative. Consumes `values` once, so
 * generators work.
 *
 * Every value must be an integer: a NaN, an infinity or a fraction is a
 * RangeError and a value that is not a number a TypeError, thrown when
 * the fold reaches it — so not for one that follows a 0.
 *
 * Each step divides by the gcd before multiplying (a / g * b), keeping
 * the intermediate as small as the math allows. An lcm past
 * Number.MAX_SAFE_INTEGER has no exact number to be returned in, so it
 * throws RangeError — after the whole input has been read, since a 0
 * further on still makes the answer 0.
 *
 *   const lcmOfA = lcm(a);
 *
 * See docs/modules/math.md.
 */
export function lcm(values: Iterable<number>): number {
  let acc = 1;
  let exact = true;
  for (const value of values) {
    checkInteger('lcm', value);
    if (value === 0) {
      return 0;
    }
    if (exact) {
      // A product past the last safe integer rounds to 2 ** 53 or more,
      // so this test never passes a rounded one.
      acc = Math.abs((acc / gcd2(acc, value)) * value);
      exact = acc <= Number.MAX_SAFE_INTEGER;
    }
  }
  if (!exact) {
    throw new RangeError(
      'morfo.lcm: the least common multiple is past Number.MAX_SAFE_INTEGER',
    );
  }
  return acc;
}

function gcd2(a: number, b: number): number {
  while (b !== 0) {
    [a, b] = [b, a % b];
  }
  return Math.abs(a);
}
