const TWO_32 = 2 ** 32;
const TWO_53 = 2 ** 53;

/**
 * Returns a uniformly random integer in `[0, n)`, or in `[lo, hi)` when
 * called with two bounds — the shape Node's own crypto.randomInt has.
 *
 * TypeScript has no integer draw, so the corpus writes
 * `Math.floor(Math.random() * n)`, which is right only while the floor
 * is not forgotten and leans, by a hair, towards some values once `n`
 * stops dividing the generator's resolution. randomInt draws 32 bits at
 * a time from Math.random() and rejects the draws above the largest
 * multiple of the range, so every value is equally likely; a range past
 * 2³² takes 53 bits from two draws. O(1) expected: fewer than two draws
 * on average, whatever the range.
 *
 * Half-open, as every host's own spelling is. `n` must be a safe integer
 * of at least 1, and `lo` and `hi` safe integers with `lo < hi` and
 * `hi - lo` a safe integer; anything else — a fraction, NaN, a value
 * past Number.MAX_SAFE_INTEGER — is a RangeError.
 *
 * Randomness is Math.random(): fine for sampling and test input, and
 * **not** suitable where unpredictability matters.
 *
 *   const die = 1 + randomInt(6);
 *   const port = randomInt(49152, 65536);
 *
 * See docs/modules/math.md.
 */
export function randomInt(n: number): number;
export function randomInt(lo: number, hi: number): number;
export function randomInt(lo: number, hi?: number): number {
  if (hi === undefined) {
    if (!Number.isSafeInteger(lo) || lo < 1) {
      throw new RangeError(
        `morfo.randomInt: n must be a safe integer of at least 1, got ${lo}`,
      );
    }
    return below(lo);
  }
  if (!Number.isSafeInteger(lo) || !Number.isSafeInteger(hi)) {
    throw new RangeError(
      `morfo.randomInt: lo and hi must be safe integers, got ${lo} and ${hi}`,
    );
  }
  if (!(lo < hi) || !Number.isSafeInteger(hi - lo)) {
    throw new RangeError(
      `morfo.randomInt: need lo < hi with hi - lo a safe integer, got ${lo} and ${hi}`,
    );
  }
  return lo + below(hi - lo);
}

/**
 * A uniform integer in [0, range), 1 <= range <= 2^53 - 1, by rejection
 * over 32 or 53 random bits. Not part of the public surface.
 */
function below(range: number): number {
  const space = range <= TWO_32 ? TWO_32 : TWO_53;
  const limit = space - (space % range);
  let draw: number;
  do {
    draw = space === TWO_32 ? bits32() : bits32() * 2 ** 21 + bits21();
  } while (draw >= limit);
  return draw % range;
}

function bits32(): number {
  return Math.floor(Math.random() * TWO_32);
}

function bits21(): number {
  return Math.floor(Math.random() * 2 ** 21);
}
