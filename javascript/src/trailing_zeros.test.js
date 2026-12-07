import test from 'node:test';
import assert from 'node:assert/strict';
import { trailingZeros } from './trailing_zeros.js';

test('trailingZeros counts the zeros below the lowest set bit', () => {
  assert.equal(trailingZeros(1), 0);
  assert.equal(trailingZeros(2), 1);
  assert.equal(trailingZeros(8), 3);
  assert.equal(trailingZeros(0b1011000), 3);
});

test('trailingZeros(0) is the width, 32', () => {
  // `31 - Math.clz32(n & -n)` answers -1 here.
  assert.equal(trailingZeros(0), 32);
});

test('trailingZeros agrees with a bit scan over a range', () => {
  for (let n = 1; n < 2048; n++) {
    let expected = 0;
    while (((n >>> expected) & 1) === 0) {
      expected++;
    }
    assert.equal(trailingZeros(n), expected, `n = ${n}`);
  }
});

test('trailingZeros handles the ends of the 32-bit range', () => {
  assert.equal(trailingZeros(-2147483648), 31);
  assert.equal(trailingZeros(0x7fffffff), 0);
  assert.equal(trailingZeros(-1), 0);
  assert.equal(trailingZeros(-4), 2);
});

test('an argument outside 32 bits or with a fraction is a RangeError', () => {
  assert.throws(() => trailingZeros(2 ** 32), RangeError);
  assert.throws(() => trailingZeros(3.5), RangeError);
  assert.throws(() => trailingZeros(NaN), RangeError);
});
