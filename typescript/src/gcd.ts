import { checkInteger } from './check_integer.ts';

/**
 * Folds the greatest common divisor over `values`, integers TypeScript
 * has no gcd for anywhere in its stdlib.
 *
 * Empty input gives 0, the fold's identity (gcd(0, x) = x), matching
 * Python's math.gcd() with no arguments. The result is never negative:
 * gcd([-4, 6]) is 2. Consumes `values` once, so generators work.
 *
 * Returns at the first prefix whose gcd is 1, since nothing divides 1
 * but itself and no later element can change the answer. Returning out
 * of a for...of calls the iterator's return(), so a generator argument
 * is *closed*, not merely left part-consumed — its remaining values are
 * unreachable afterwards. lcm()'s zero short-circuit already does this.
 *
 * Every value must be an integer: a NaN, an infinity or a fraction is a
 * RangeError and a value that is not a number a TypeError, thrown when
 * the fold reaches it. Euclid's loop ends on a remainder of 0, which a
 * NaN never gives. An integer past Number.MAX_SAFE_INTEGER is read as
 * the number it is.
 *
 *   const lcmOfA = lcm(a);
 *   const gcdOfB = gcd(b);
 *
 * See docs/modules/math.md.
 */
export function gcd(values: Iterable<number>): number {
  let acc = 0;
  for (const value of values) {
    checkInteger('gcd', value);
    let a = acc;
    let b = value;
    while (b !== 0) {
      [a, b] = [b, a % b];
    }
    acc = Math.abs(a);
    if (acc === 1) {
      return 1;
    }
  }
  return acc;
}
