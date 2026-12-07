import assert from 'node:assert/strict';
import { test } from 'node:test';

import { maxBy } from './max_by.ts';
import { minBy } from './min_by.ts';
import { popcount } from './popcount.ts';
import { trailingZeros } from './trailing_zeros.ts';
import { minMax } from './min_max.ts';
import { modPow } from './mod_pow.ts';
import { bitWidth } from './bit_width.ts';
import { randomInt } from './random_int.ts';

// --- maxBy / minBy ----------------------------------------------------

test('maxBy and minBy compare by the key', () => {
  const words = ['aaa', 'b', 'cccc', 'dd'];
  assert.equal(
    maxBy(words, (w) => w.length),
    'cccc',
  );
  assert.equal(
    minBy(words, (w) => w.length),
    'b',
  );
});

test('ties go to the first element', () => {
  const first = { id: 1, score: 9 };
  const second = { id: 2, score: 9 };
  const values = [first, second];
  assert.equal(
    maxBy(values, (v) => v.score),
    first,
  );
  assert.equal(
    minBy(values, (v) => v.score),
    first,
  );
});

test('the key is called once per element', () => {
  let calls = 0;
  maxBy([3, 1, 4, 1, 5], (v) => {
    calls++;
    return v;
  });
  assert.equal(calls, 5);

  calls = 0;
  minBy([3, 1, 4, 1, 5], (v) => {
    calls++;
    return v;
  });
  assert.equal(calls, 5);
});

test('empty input has no maximum and no minimum', () => {
  assert.throws(() => maxBy([], (v) => v), RangeError);
  assert.throws(() => minBy([], (v) => v), RangeError);
});

test('maxBy and minBy read a generator', () => {
  function* words(): Generator<string> {
    yield* ['pear', 'fig', 'banana'];
  }
  assert.equal(
    maxBy(words(), (w) => w.length),
    'banana',
  );
  assert.equal(
    minBy(words(), (w) => w.length),
    'fig',
  );
});

test('a one-element input is its own maximum and minimum', () => {
  assert.equal(
    maxBy([7], (v) => v),
    7,
  );
  assert.equal(
    minBy([7], (v) => v),
    7,
  );
});

test('the key may be a string', () => {
  const rows = [{ name: 'ada' }, { name: 'zoe' }, { name: 'bob' }];
  assert.equal(maxBy(rows, (r) => r.name).name, 'zoe');
  assert.equal(minBy(rows, (r) => r.name).name, 'ada');
});

// --- popcount ---------------------------------------------------------

function referencePopcount(n: number): number {
  let total = 0;
  for (let i = 0; i < 32; i++) {
    total += (n >>> i) & 1;
  }
  return total;
}

test('popcount counts the one bits', () => {
  assert.equal(popcount(0), 0);
  assert.equal(popcount(1), 1);
  assert.equal(popcount(0b1011), 3);
  assert.equal(popcount(255), 8);
  assert.equal(popcount(0x7fffffff), 31);
});

test('popcount reads a negative argument as a 32-bit pattern', () => {
  assert.equal(popcount(-1), 32);
  assert.equal(popcount(-2), 31);
  assert.equal(popcount(-2147483648), 1);
});

test('popcount agrees with the bit-by-bit count', () => {
  for (let n = -1000; n <= 1000; n++) {
    assert.equal(popcount(n), referencePopcount(n), `n = ${n}`);
  }
  for (let i = 0; i < 32; i++) {
    assert.equal(popcount((1 << i) | 0), 1, `bit ${i}`);
  }
});

test('popcount refuses what is not a 32-bit integer', () => {
  assert.throws(() => popcount(1.5), RangeError);
  assert.throws(() => popcount(2 ** 32), RangeError);
  assert.throws(() => popcount(0x80000000), RangeError);
  assert.throws(() => popcount(NaN), RangeError);
});

// --- trailingZeros ----------------------------------------------------

test('trailingZeros counts the zeros below the lowest one bit', () => {
  assert.equal(trailingZeros(1), 0);
  assert.equal(trailingZeros(2), 1);
  assert.equal(trailingZeros(8), 3);
  assert.equal(trailingZeros(0b1011000), 3);
});

test('trailingZeros(0) is the width', () => {
  assert.equal(trailingZeros(0), 32);
});

test('trailingZeros reads a negative argument as a 32-bit pattern', () => {
  assert.equal(trailingZeros(-1), 0);
  assert.equal(trailingZeros(-8), 3);
  assert.equal(trailingZeros(-2147483648), 31);
});

test('trailingZeros finds each single bit where it sits', () => {
  for (let i = 0; i < 32; i++) {
    assert.equal(trailingZeros((1 << i) | 0), i, `bit ${i}`);
  }
});

test('trailingZeros refuses what is not a 32-bit integer', () => {
  assert.throws(() => trailingZeros(1.5), RangeError);
  assert.throws(() => trailingZeros(2 ** 32), RangeError);
  assert.throws(() => trailingZeros(NaN), RangeError);
});

// --- minMax ------------------------------------------------------------

test('minMax returns the smallest and the largest', () => {
  assert.deepEqual(minMax([3, 1, 2]), [1, 3]);
  assert.deepEqual(minMax([-5, 10, 0, 7]), [-5, 10]);
  assert.deepEqual(minMax(['pear', 'apple', 'zoo']), ['apple', 'zoo']);
  assert.deepEqual(minMax([3n, -2n, 9n]), [-2n, 9n]);
});

test('a single element is both', () => {
  assert.deepEqual(minMax([4]), [4, 4]);
});

test('ties go to the first of the equal smallest and largest', () => {
  class Score {
    readonly v: number;
    readonly id: string;
    constructor(v: number, id: string) {
      this.v = v;
      this.id = id;
    }
    valueOf(): number {
      return this.v;
    }
  }
  const a = new Score(1, 'a');
  const b = new Score(9, 'b');
  const c = new Score(1, 'c');
  const d = new Score(9, 'd');
  const [lo, hi] = minMax([a, b, c, d]);
  assert.equal(lo, a);
  assert.equal(hi, b);
});

test('one pass, so a generator works', () => {
  function* gen(): Generator<number> {
    yield 5;
    yield 2;
    yield 8;
  }
  assert.deepEqual(minMax(gen()), [2, 8]);
  assert.deepEqual(minMax(new Set([4, 6, 1])), [1, 6]);
});

test('empty input throws RangeError, as max and min do', () => {
  assert.throws(() => minMax([]), RangeError);
  assert.throws(() => minMax([]), /empty input/);
});

test('any length works, where the spread throws', () => {
  const values = Array.from(
    { length: 300_000 },
    (_, i) => (i * 7919) % 300_000,
  );
  assert.deepEqual(minMax(values), [0, 299_999]);
});

test('a NaN is both answers, wherever it stands', () => {
  for (const values of [
    [NaN, 1, 3],
    [1, NaN, 3],
    [1, 3, NaN],
    [3, NaN, 1, NaN],
    [NaN],
  ]) {
    const [lo, hi] = minMax(values);
    assert.ok(Number.isNaN(lo) && Number.isNaN(hi), String(values));
  }
});

test('minMax agrees with min and max over random arrays', () => {
  for (let t = 0; t < 200; t++) {
    const n = 1 + (t % 50);
    const values = Array.from({ length: n }, () =>
      Math.floor(Math.random() * 100 - 50),
    );
    assert.deepEqual(minMax(values), [
      Math.min(...values),
      Math.max(...values),
    ]);
  }
});

// --- modPow ------------------------------------------------------------

// The reference: square and multiply over BigInt, the result in [0, mod).
function reference(base: bigint, exp: bigint, mod: bigint): bigint {
  let result = 1n % mod;
  let b = ((base % mod) + mod) % mod;
  for (let e = exp; e > 0n; e >>= 1n) {
    if (e & 1n) result = (result * b) % mod;
    b = (b * b) % mod;
  }
  return result;
}

// A deterministic generator, so a failure names a reproducible case.
function rng(seed: number): () => number {
  let s = seed >>> 0;
  return () => {
    s = (Math.imul(s, 1664525) + 1013904223) >>> 0;
    return s / 2 ** 32;
  };
}

test('modPow raises and reduces', () => {
  assert.equal(modPow(3, 200, 1_000_000_007), 136318165);
  assert.equal(modPow(2, 10, 1000), 24);
  assert.equal(modPow(7, 1, 13), 7);
  assert.equal(modPow(3n, 200n, 1_000_000_007n), 136318165n);
});

test('a negative base is reduced first, so the result is in [0, mod)', () => {
  assert.equal(modPow(-2, 3, 5), 2);
  assert.equal(modPow(-2n, 3n, 5n), 2n);
  assert.equal(modPow(-1, 1, 1_000_000_007), 1_000_000_006);
});

test('exp 0 gives 1 % mod, and mod 1 gives 0 for every input', () => {
  assert.equal(modPow(5, 0, 7), 1);
  assert.equal(modPow(0, 0, 7), 1);
  assert.equal(modPow(5, 0, 1), 0);
  assert.equal(modPow(5, 9, 1), 0);
  assert.equal(modPow(-5, 9, 1), 0);
  assert.equal(modPow(5n, 0n, 1n), 0n);
  assert.equal(modPow(0n, 0n, 9n), 1n);
});

test('the result type follows the inputs', () => {
  assert.equal(typeof modPow(2, 5, 7), 'number');
  assert.equal(typeof modPow(2, 5, 2 ** 52), 'number');
  assert.equal(typeof modPow(2n, 5n, 7n), 'bigint');
});

test('mixing numbers and bigints is a TypeError', () => {
  // The overloads refuse these at compile time; the casts let them run.
  const loose = modPow as (...args: unknown[]) => unknown;
  assert.throws(() => loose(2n, 5, 7), TypeError);
  assert.throws(() => loose(2, 5n, 7), TypeError);
  assert.throws(() => loose(2, 5, 7n), TypeError);
  assert.throws(() => loose('2', 5, 7), TypeError);
});

test('mod below 1 and a negative exp are RangeErrors', () => {
  assert.throws(() => modPow(2, 5, 0), RangeError);
  assert.throws(() => modPow(2, 5, -7), RangeError);
  assert.throws(() => modPow(2, -1, 7), RangeError);
  assert.throws(() => modPow(2n, 5n, 0n), RangeError);
  assert.throws(() => modPow(2n, -1n, 7n), RangeError);
});

test('a fraction, NaN, Infinity or an unsafe number is a RangeError', () => {
  assert.throws(() => modPow(2.5, 5, 7), RangeError);
  assert.throws(() => modPow(2, 1.5, 7), RangeError);
  assert.throws(() => modPow(2, 5, 7.5), RangeError);
  assert.throws(() => modPow(NaN, 5, 7), RangeError);
  assert.throws(() => modPow(2, Infinity, 7), RangeError);
  assert.throws(() => modPow(2 ** 53, 5, 7), RangeError);
  assert.throws(() => modPow(2, 5, 2 ** 53), RangeError);
});

test('the products stay exact on both sides of sqrt(2^53)', () => {
  // 94906265 is the largest modulus whose residues multiply exactly in a
  // double; one above it the number loop would round.
  for (const mod of [94906265, 94906266, 94906267, 1_000_000_007]) {
    const base = mod - 1;
    assert.equal(modPow(base, 2, mod), 1, `mod = ${mod}`);
    assert.equal(
      modPow(base - 1, 3, mod),
      Number(reference(BigInt(base - 1), 3n, BigInt(mod))),
      `mod = ${mod}`,
    );
  }
});

test('modPow agrees with a BigInt loop on random numbers', () => {
  const random = rng(42);
  const draw = (limit: number): number => Math.floor(random() * limit);
  for (let i = 0; i < 3000; i++) {
    // Moduli under, around and far above 2^26.5, up to the safe limit.
    const scale = [100, 2 ** 26, 2 ** 27, 2 ** 40, Number.MAX_SAFE_INTEGER][
      i % 5
    ];
    const mod = 1 + draw(scale);
    const base = draw(2 * Number.MAX_SAFE_INTEGER) - Number.MAX_SAFE_INTEGER;
    const exp = draw(i % 2 ? 1e6 : Number.MAX_SAFE_INTEGER);
    const got = modPow(base, exp, mod);
    const want = Number(reference(BigInt(base), BigInt(exp), BigInt(mod)));
    assert.equal(got, want, `modPow(${base}, ${exp}, ${mod})`);
    assert.ok(got >= 0 && got < mod);
  }
});

test('modPow agrees with a BigInt loop on huge bigints', () => {
  const random = rng(7);
  const bigDraw = (bits: number): bigint => {
    let v = 0n;
    for (let b = 0; b < bits; b += 30) {
      v = (v << 30n) | BigInt(Math.floor(random() * 2 ** 30));
    }
    return v;
  };
  for (let i = 0; i < 300; i++) {
    const mod = 1n + bigDraw(30 + (i % 10) * 60);
    const base = (i % 3 === 0 ? -1n : 1n) * bigDraw(700);
    const exp = bigDraw(10 + (i % 7) * 40);
    const got = modPow(base, exp, mod);
    assert.equal(got, reference(base, exp, mod));
    assert.ok(got >= 0n && got < mod);
  }
  // A Mersenne prime modulus: Fermat's little theorem.
  const p = 2n ** 127n - 1n;
  assert.equal(modPow(3n, p - 1n, p), 1n);
});

// --- bitWidth ---------------------------------------------------------

test('bitWidth counts the bits needed to write n, and 0 for 0', () => {
  assert.equal(bitWidth(0), 0);
  assert.equal(bitWidth(1), 1);
  assert.equal(bitWidth(10), 4);
  assert.equal(bitWidth(256), 9);
  assert.equal(bitWidth(0x7fffffff), 31);
});

test('bitWidth agrees with the binary string length', () => {
  for (let n = 1; n < 4096; n++) {
    assert.equal(bitWidth(n), n.toString(2).length, `n = ${n}`);
  }
});

test('a negative n is 32 bits wide', () => {
  assert.equal(bitWidth(-1), 32);
  assert.equal(bitWidth(-2147483648), 32);
});

test('bitWidth refuses what does not fit in 32 bits', () => {
  assert.throws(() => bitWidth(2 ** 31), RangeError);
  assert.throws(() => bitWidth(1.5), RangeError);
  assert.throws(() => bitWidth(NaN), RangeError);
});

// --- randomInt --------------------------------------------------------

test('randomInt(n) is half-open and reaches every value', () => {
  const seen = new Set<number>();
  for (let i = 0; i < 2000; i++) {
    const v = randomInt(6);
    assert.ok(Number.isInteger(v) && v >= 0 && v < 6, `${v}`);
    seen.add(v);
  }
  assert.equal(seen.size, 6);
  assert.equal(randomInt(1), 0);
});

test('randomInt(lo, hi) is half-open', () => {
  const seen = new Set<number>();
  for (let i = 0; i < 2000; i++) {
    const v = randomInt(-3, 2);
    assert.ok(Number.isInteger(v) && v >= -3 && v < 2, `${v}`);
    seen.add(v);
  }
  assert.deepEqual(
    [...seen].sort((a, b) => a - b),
    [-3, -2, -1, 0, 1],
  );
});

test('randomInt is unbiased over a range that does not divide 2^32', () => {
  const counts = [0, 0, 0];
  const draws = 60000;
  for (let i = 0; i < draws; i++) counts[randomInt(3)]++;
  const expected = draws / 3;
  const chi = counts.reduce(
    (sum, c) => sum + (c - expected) ** 2 / expected,
    0,
  );
  assert.ok(chi < 13.8, `chi-square ${chi}, counts ${counts}`);
});

test('a range past 2^32 stays in range and reaches both halves', () => {
  const n = 2 ** 40 + 7;
  let low = 0;
  for (let i = 0; i < 2000; i++) {
    const v = randomInt(n);
    assert.ok(Number.isSafeInteger(v) && v >= 0 && v < n, `${v}`);
    if (v < n / 2) low++;
  }
  assert.ok(low > 800 && low < 1200, `${low} of 2000 in the low half`);
  assert.ok(randomInt(Number.MAX_SAFE_INTEGER) >= 0);
});

test('randomInt refuses an empty range, a fraction or an unsafe value', () => {
  assert.throws(() => randomInt(0), RangeError);
  assert.throws(() => randomInt(2.5), RangeError);
  assert.throws(() => randomInt(NaN), RangeError);
  assert.throws(() => randomInt(2 ** 53), RangeError);
  assert.throws(() => randomInt(5, 5), RangeError);
  assert.throws(() => randomInt(5, 4), RangeError);
  assert.throws(() => randomInt(0, 2 ** 53), RangeError);
  assert.throws(
    () => randomInt(-Number.MAX_SAFE_INTEGER, Number.MAX_SAFE_INTEGER),
    RangeError,
  );
});
