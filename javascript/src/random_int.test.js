import test from 'node:test';
import assert from 'node:assert/strict';
import { randomInt } from './random_int.js';

test('randomInt(n) is half-open: [0, n)', () => {
  const seen = new Set();
  for (let i = 0; i < 2000; i++) {
    const v = randomInt(6);
    assert.ok(Number.isInteger(v) && v >= 0 && v < 6, `${v}`);
    seen.add(v);
  }
  assert.equal(seen.size, 6);
});

test('randomInt(1) is always 0', () => {
  for (let i = 0; i < 50; i++) assert.equal(randomInt(1), 0);
});

test('randomInt(lo, hi) is half-open: [lo, hi)', () => {
  const seen = new Set();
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
  const n = 3;
  const counts = [0, 0, 0];
  const draws = 60000;
  for (let i = 0; i < draws; i++) counts[randomInt(n)]++;
  // chi-square with 2 degrees of freedom; 13.8 is p = 0.001
  const expected = draws / n;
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
});

test('the widest range allowed is MAX_SAFE_INTEGER', () => {
  for (let i = 0; i < 200; i++) {
    const v = randomInt(Number.MAX_SAFE_INTEGER);
    assert.ok(Number.isSafeInteger(v) && v >= 0);
    const w = randomInt(-(2 ** 52), 2 ** 52 - 1);
    assert.ok(w >= -(2 ** 52) && w < 2 ** 52 - 1);
  }
});

test('n below 1, a fraction or an unsafe value is a RangeError', () => {
  assert.throws(() => randomInt(0), RangeError);
  assert.throws(() => randomInt(-5), RangeError);
  assert.throws(() => randomInt(2.5), RangeError);
  assert.throws(() => randomInt(NaN), RangeError);
  assert.throws(() => randomInt(Infinity), RangeError);
  assert.throws(() => randomInt(2 ** 53), RangeError);
  assert.throws(() => randomInt(10n), RangeError);
});

test('lo >= hi, or bounds that are not safe integers, is a RangeError', () => {
  assert.throws(() => randomInt(5, 5), RangeError);
  assert.throws(() => randomInt(5, 4), RangeError);
  assert.throws(() => randomInt(0.5, 4), RangeError);
  assert.throws(() => randomInt(0, 2 ** 53), RangeError);
  assert.throws(
    () => randomInt(-Number.MAX_SAFE_INTEGER, Number.MAX_SAFE_INTEGER),
    RangeError,
  );
});
