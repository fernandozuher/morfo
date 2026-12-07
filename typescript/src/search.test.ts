import assert from 'node:assert/strict';
import { test } from 'node:test';

import { lowerBound } from './lower_bound.ts';
import { upperBound } from './upper_bound.ts';
import { search } from './search.ts';
import { binarySearch } from './binary_search.ts';

test('lowerBound puts the value before its equals', () => {
  const values = [1, 2, 2, 2, 3];
  assert.equal(lowerBound(values, 2), 1);
  assert.equal(lowerBound(values, 1), 0);
  assert.equal(lowerBound(values, 3), 4);
});

test('upperBound puts the value after its equals', () => {
  const values = [1, 2, 2, 2, 3];
  assert.equal(upperBound(values, 2), 4);
  assert.equal(upperBound(values, 1), 1);
  assert.equal(upperBound(values, 3), 5);
});

test('the two bounds delimit the run of equal elements', () => {
  const values = [1, 2, 2, 2, 3];
  assert.equal(upperBound(values, 2) - lowerBound(values, 2), 3);
  assert.equal(upperBound(values, 9) - lowerBound(values, 9), 0);
});

test('both bounds answer 0 on empty input', () => {
  assert.equal(lowerBound([], 1), 0);
  assert.equal(upperBound([], 1), 0);
});

test('both bounds answer the length above every element', () => {
  assert.equal(lowerBound([1, 2, 3], 9), 3);
  assert.equal(upperBound([1, 2, 3], 9), 3);
});

test('both bounds answer 0 below every element', () => {
  assert.equal(lowerBound([1, 2, 3], 0), 0);
  assert.equal(upperBound([1, 2, 3], 0), 0);
});

test('the bounds are the insertion point that keeps the order', () => {
  const values = [10, 20, 30, 40, 50];
  for (const x of [5, 20, 25, 50, 55]) {
    const at = lowerBound(values, x);
    const spliced = [...values];
    spliced.splice(at, 0, x);
    assert.deepEqual(
      spliced,
      [...spliced].sort((a, b) => a - b),
    );
  }
});

test('the bounds work on strings', () => {
  const words = ['ant', 'bee', 'bee', 'cow'];
  assert.equal(lowerBound(words, 'bee'), 1);
  assert.equal(upperBound(words, 'bee'), 3);
});

test('the bounds narrow a long array', () => {
  const values = Array.from({ length: 100_000 }, (_, i) => i * 2);
  assert.equal(lowerBound(values, 99_998), 49_999);
  assert.equal(upperBound(values, 99_999), 50_000);
});

test('search finds a run and reports where it starts', () => {
  assert.equal(search([1, 2, 3, 4, 5], [3, 4]), 2);
  assert.equal(search([1, 2, 3], [1]), 0);
  assert.equal(search([1, 2, 3], [3]), 2);
});

test('search reports -1 when the run is absent', () => {
  assert.equal(search([1, 2, 3], [2, 4]), -1);
  assert.equal(search([], [1]), -1);
  assert.equal(search([1, 2], [1, 2, 3]), -1);
});

test('search restarts after a partial match', () => {
  assert.equal(search([1, 1, 2], [1, 2]), 1);
  assert.equal(search(['a', 'a', 'a', 'b'], ['a', 'a', 'b']), 1);
});

test('an empty sub is found at 0', () => {
  assert.equal(search([1, 2, 3], []), 0);
  assert.equal(search([], []), 0);
});

// --- binarySearch ------------------------------------------------------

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
  assert.equal(binarySearch([undefined] as unknown as number[], 9), false);
});

test('duplicates and strings', () => {
  assert.equal(binarySearch([2, 2, 2], 2), true);
  assert.equal(binarySearch(['ant', 'bee', 'cat'], 'bee'), true);
  assert.equal(binarySearch(['ant', 'bee', 'cat'], 'bird'), false);
});

test('equality is ===: NaN is never found, and 0 finds -0', () => {
  assert.equal(binarySearch([NaN], NaN), false);
  assert.equal(binarySearch([-1, -0, 1], 0), true);
  assert.equal(binarySearch<unknown>([1, 2, 3], '2'), false);
});

test('binarySearch agrees with includes on every value around a sorted array', () => {
  const values = [0, 0, 1, 1, 1, 4, 9, 9];
  for (let x = -2; x <= 11; x++) {
    assert.equal(binarySearch(values, x), values.includes(x), `x = ${x}`);
  }
});
