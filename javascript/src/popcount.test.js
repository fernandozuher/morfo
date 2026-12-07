import test from 'node:test';
import assert from 'node:assert/strict';
import { popcount } from './popcount.js';

test('popcount counts the set bits', () => {
  assert.equal(popcount(0), 0);
  assert.equal(popcount(1), 1);
  assert.equal(popcount(0b1011), 3);
  assert.equal(popcount(255), 8);
});

test('popcount agrees with a binary string count over a range', () => {
  for (let n = 0; n < 2048; n++) {
    const expected = n
      .toString(2)
      .split('')
      .filter((c) => c === '1').length;
    assert.equal(popcount(n), expected, `n = ${n}`);
  }
});

test('popcount handles the top of the 32-bit range', () => {
  assert.equal(popcount(0x7fffffff), 31);
  assert.equal(popcount(-1), 32);
  assert.equal(popcount(-2147483648), 1);
});

test('a negative n counts its two-complement bits', () => {
  assert.equal(popcount(-3), 31);
});

test('an argument outside 32 bits or with a fraction is a RangeError', () => {
  assert.throws(() => popcount(2 ** 31), RangeError);
  assert.throws(() => popcount(1.5), RangeError);
  assert.throws(() => popcount(NaN), RangeError);
  assert.throws(() => popcount(Infinity), RangeError);
});
