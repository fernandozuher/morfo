/**
 * Returns the sum of all values in `values`.
 *
 * Fractions are summed exactly: the result is the true sum rounded once, so
 * sum([0.1, 0.2, 0.3]) is 0.6, as Math.sumPrecise gives and a hand-written
 * loop does not. It runs on any engine, Math.sumPrecise being too new for
 * some. A total past the range of a number gives Infinity, as a loop does.
 *
 * Empty input returns 0, and a sum of nothing but -0 is -0, as it is for
 * Math.sumPrecise and in the ports with a float sum.
 *
 *   const total = sum(prices);
 *   const delta = sum([a, b, c]);
 *
 * See docs/modules/math.md.
 */
export function sum<T extends number>(values: Iterable<T>): T {
  // Whole numbers add exactly until a value or the total leaves the safe range.
  // The total starts from -0, the one seed that leaves a sum of nothing but
  // negative zeros as it is: -0 + -0 is -0, and -0 plus anything else is that.
  let total = -0;
  let empty = true;
  let partials: number[] | null = null;
  let special = 0;
  for (const value of values) {
    empty = false;
    if (partials === null) {
      if (Number.isSafeInteger(value) && Number.isSafeInteger(total + value)) {
        total += value;
        continue;
      }
      partials = total === 0 ? [] : [total];
    }
    if (special !== 0 || !Number.isFinite(value)) {
      special += value;
      continue;
    }
    special = addExact(partials, value);
  }
  if (partials === null) return (empty ? 0 : total) as T;
  return (special !== 0 ? special : roundExact(partials)) as T;
}

function addExact(partials: number[], value: number): number {
  let x = value;
  let i = 0;
  for (let y of partials) {
    if (Math.abs(x) < Math.abs(y)) [x, y] = [y, x];
    const hi = x + y;
    if (!Number.isFinite(hi)) return hi;
    const lo = y - (hi - x);
    if (lo !== 0) partials[i++] = lo;
    x = hi;
  }
  partials.length = i;
  partials.push(x);
  return 0;
}

function roundExact(partials: number[]): number {
  let n = partials.length;
  if (n === 0) return 0;
  let hi = partials[--n];
  let lo = 0;
  while (n > 0) {
    const x = hi;
    const y = partials[--n];
    hi = x + y;
    lo = y - (hi - x);
    if (lo !== 0) break;
  }
  // Rounding hi found a tie, and what lies below it breaks the tie.
  if (
    n > 0 &&
    ((lo < 0 && partials[n - 1] < 0) || (lo > 0 && partials[n - 1] > 0))
  ) {
    const y = lo * 2;
    const x = hi + y;
    if (y === x - hi) hi = x;
  }
  return hi;
}
