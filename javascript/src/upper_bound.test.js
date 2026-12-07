import test from 'node:test';
import assert from 'node:assert/strict';
import { upperBound } from './upper_bound.js';
import { lowerBound } from './lower_bound.js';

test('upperBound finds the first position after x', () => {
  const values = [1, 2, 2, 2, 5];
  assert.equal(upperBound(values, 2), 4);
  assert.equal(upperBound(values, 1), 1);
  assert.equal(upperBound(values, 5), 5);
});

test('upperBound answers the insertion point for an absent value', () => {
  const values = [1, 3, 5, 7];
  assert.equal(upperBound(values, 0), 0);
  assert.equal(upperBound(values, 4), 2);
  assert.equal(upperBound(values, 8), 4);
});

test('upperBound handles the boundaries', () => {
  assert.equal(upperBound([], 3), 0);
  assert.equal(upperBound([3], 3), 1);
  assert.equal(upperBound([3], 2), 0);
});

test('the two bounds bracket the run of equal elements', () => {
  const values = [1, 2, 2, 2, 5, 5, 9];
  for (const x of [0, 1, 2, 3, 5, 9, 10]) {
    const run = upperBound(values, x) - lowerBound(values, x);
    assert.equal(run, values.filter((v) => v === x).length);
  }
});

test('upperBound agrees with a linear scan on every position', () => {
  const values = [0, 0, 1, 1, 1, 4, 9, 9];
  for (let x = -1; x <= 10; x++) {
    const expected = values.findIndex((v) => x < v);
    assert.equal(
      upperBound(values, x),
      expected === -1 ? values.length : expected,
    );
  }
});
