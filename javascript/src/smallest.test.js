import test from 'node:test';
import assert from 'node:assert/strict';
import { smallest } from './smallest.js';
import { largest } from './largest.js';

const byNumber = (x, y) => x - y;

test('smallest gives the k smallest, ascending', () => {
  assert.deepEqual(smallest([7, 2, 9, 4, 1], 3), [1, 2, 4]);
});

test('largest gives the k largest, descending', () => {
  assert.deepEqual(largest([7, 2, 9, 4, 1], 3), [9, 7, 4]);
});

test('numbers are ordered as numbers, never as text', () => {
  assert.deepEqual(smallest([10, 9, 1, 100], 2), [1, 9]);
  assert.deepEqual(largest([10, 9, 1, 100], 2), [100, 10]);
});

test('a k at or past the length gives every element, sorted', () => {
  assert.deepEqual(smallest([3, 1, 2], 3), [1, 2, 3]);
  assert.deepEqual(smallest([3, 1, 2], 10), [1, 2, 3]);
  assert.deepEqual(largest([3, 1, 2], 3), [3, 2, 1]);
  assert.deepEqual(largest([3, 1, 2], 10), [3, 2, 1]);
  assert.deepEqual(smallest([], 2), []);
  assert.deepEqual(largest([], 2), []);
});

test('a k of 0 gives an empty array', () => {
  assert.deepEqual(smallest([3, 1, 2], 0), []);
  assert.deepEqual(largest([3, 1, 2], 0), []);
});

test('a negative or fractional k is a RangeError', () => {
  for (const f of [smallest, largest]) {
    assert.throws(() => f([1, 2], -1), RangeError);
    assert.throws(() => f([1, 2], 1.5), RangeError);
    assert.throws(() => f([1, 2], NaN), RangeError);
  }
});

test('the input is never modified', () => {
  const values = [5, 1, 4, 2, 3];
  smallest(values, 2);
  largest(values, 2);
  assert.deepEqual(values, [5, 1, 4, 2, 3]);
});

test('duplicates are kept as many times as they occur', () => {
  assert.deepEqual(smallest([2, 1, 2, 1, 3], 3), [1, 1, 2]);
  assert.deepEqual(largest([2, 1, 2, 1, 3], 3), [3, 2, 2]);
});

test('any iterable is read', () => {
  function* five() {
    yield* [5, 3, 4, 1, 2];
  }
  assert.deepEqual(smallest(five(), 2), [1, 2]);
  assert.deepEqual(largest(new Set([5, 3, 4]), 2), [5, 4]);
  assert.deepEqual(smallest('dbca', 2), ['a', 'b']);
});

test('both agree with a sorted copy over many random arrays', () => {
  for (let round = 0; round < 1000; round++) {
    const n = round % 23;
    const values = Array.from({ length: n }, () =>
      Math.floor(Math.random() * 12),
    );
    const k = Math.floor(Math.random() * (n + 3));
    const sorted = [...values].sort(byNumber);
    assert.deepEqual(
      smallest(values, k),
      sorted.slice(0, k),
      `${values} k=${k}`,
    );
    assert.deepEqual(
      largest(values, k),
      sorted.reverse().slice(0, k),
      `${values} k=${k}`,
    );
  }
});
