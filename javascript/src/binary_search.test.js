import test from 'node:test';
import assert from 'node:assert/strict';
import { binarySearch } from './binary_search.js';

test('binarySearch finds a present value', () => {
  const values = [1, 2, 3, 5, 8];
  assert.equal(binarySearch(values, 5), true);
  assert.equal(binarySearch(values, 1), true);
  assert.equal(binarySearch(values, 8), true);
});

test('binarySearch answers false for an absent value', () => {
  assert.equal(binarySearch([1, 2, 3, 5, 8], 4), false);
});

test('empty input answers false', () => {
  assert.equal(binarySearch([], 3), false);
});

test('below and above every element answer false, without reading past the end', () => {
  const values = [1, 2, 3, 5, 8];
  assert.equal(binarySearch(values, 0), false);
  assert.equal(binarySearch(values, 9), false);
  assert.equal(binarySearch([undefined], 9), false);
});

test('duplicates and strings', () => {
  assert.equal(binarySearch([2, 2, 2], 2), true);
  assert.equal(binarySearch(['ant', 'bee', 'cat'], 'bee'), true);
  assert.equal(binarySearch(['ant', 'bee', 'cat'], 'bird'), false);
});

test('equality is ===: NaN is never found, and 0 finds -0', () => {
  assert.equal(binarySearch([NaN], NaN), false);
  assert.equal(binarySearch([-1, -0, 1], 0), true);
  assert.equal(binarySearch([1, 2, 3], '2'), false);
});

test('binarySearch agrees with includes on every value around a sorted array', () => {
  const values = [0, 0, 1, 1, 1, 4, 9, 9];
  for (let x = -2; x <= 11; x++) {
    assert.equal(binarySearch(values, x), values.includes(x), `x = ${x}`);
  }
});
