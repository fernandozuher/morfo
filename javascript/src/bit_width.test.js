import test from 'node:test';
import assert from 'node:assert/strict';
import { bitWidth } from './bit_width.js';

test('bitWidth counts the bits needed to write n', () => {
  assert.equal(bitWidth(1), 1);
  assert.equal(bitWidth(10), 4);
  assert.equal(bitWidth(255), 8);
  assert.equal(bitWidth(256), 9);
});

test('bitWidth of 0 is 0', () => {
  assert.equal(bitWidth(0), 0);
});

test('bitWidth agrees with the binary string length over a range', () => {
  for (let n = 1; n < 4096; n++) {
    assert.equal(bitWidth(n), n.toString(2).length, `n = ${n}`);
  }
  assert.equal(bitWidth(0x7fffffff), 31);
});

test('a negative n is 32 bits wide, its two-complement top bit set', () => {
  assert.equal(bitWidth(-1), 32);
  assert.equal(bitWidth(-2147483648), 32);
});

test('an argument outside 32 bits or with a fraction is a RangeError', () => {
  assert.throws(() => bitWidth(2 ** 31), RangeError);
  assert.throws(() => bitWidth(1.5), RangeError);
  assert.throws(() => bitWidth(NaN), RangeError);
  assert.throws(() => bitWidth(Infinity), RangeError);
});
