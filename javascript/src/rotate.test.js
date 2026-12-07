import test from 'node:test';
import assert from 'node:assert/strict';
import { rotate } from './rotate.js';

test('a positive k rotates left', () => {
  assert.deepEqual(rotate([1, 2, 3, 4], 1), [2, 3, 4, 1]);
  assert.deepEqual(rotate([1, 2, 3, 4], 3), [4, 1, 2, 3]);
});

test('a negative k rotates right', () => {
  assert.deepEqual(rotate([1, 2, 3, 4], -1), [4, 1, 2, 3]);
  assert.deepEqual(rotate([1, 2, 3, 4], -5), [4, 1, 2, 3]);
});

test('k is reduced modulo the length', () => {
  assert.deepEqual(rotate([1, 2, 3], 3), [1, 2, 3]);
  assert.deepEqual(rotate([1, 2, 3], 7), [2, 3, 1]);
  assert.deepEqual(rotate([1, 2, 3], -7), [3, 1, 2]);
  assert.deepEqual(rotate([1, 2, 3], 0), [1, 2, 3]);
});

test('rotate works in place and returns the same array', () => {
  const values = [1, 2, 3];
  assert.equal(rotate(values, 1), values);
  assert.deepEqual(values, [2, 3, 1]);
});

test('empty and single-element input come back unchanged', () => {
  assert.deepEqual(rotate([], 3), []);
  assert.deepEqual(rotate([9], 3), [9]);
});

test('a non-integer k is a RangeError', () => {
  assert.throws(() => rotate([1, 2, 3], 1.5), RangeError);
  assert.throws(() => rotate([1, 2, 3], NaN), RangeError);
});

test('rotate handles a length no argument list could', () => {
  // `values.push(...values.splice(0, k))` throws RangeError here.
  const values = Array.from({ length: 200_000 }, (_, i) => i);
  rotate(values, 150_000);
  assert.equal(values[0], 150_000);
  assert.equal(values.at(-1), 149_999);
  assert.equal(values.length, 200_000);
});

test('rotating by k then by -k restores the order', () => {
  const values = [1, 2, 3, 4, 5, 6, 7];
  const before = [...values];
  rotate(values, 3);
  rotate(values, -3);
  assert.deepEqual(values, before);
});
