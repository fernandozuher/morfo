import test from 'node:test';
import assert from 'node:assert/strict';
import { search } from './search.js';

test('search finds a contiguous run', () => {
  assert.equal(search([1, 2, 3, 4], [2, 3]), 1);
  assert.equal(search([1, 2, 3, 4], [1]), 0);
  assert.equal(search([1, 2, 3, 4], [4]), 3);
  assert.equal(search([1, 2, 3, 4], [1, 2, 3, 4]), 0);
});

test('search reports the first occurrence', () => {
  assert.equal(search([0, 1, 0, 1, 0], [0, 1]), 0);
  assert.equal(search([9, 0, 1, 0, 1], [0, 1]), 1);
});

test('search answers -1 when there is no occurrence', () => {
  assert.equal(search([1, 2, 3], [2, 4]), -1);
  assert.equal(search([1, 2, 3], [3, 4]), -1);
  assert.equal(search([], [1]), -1);
});

test('search will not match a run split across the end', () => {
  assert.equal(search([1, 2, 3], [3, 1]), -1);
});

test('an empty sub is found at 0, even in an empty sequence', () => {
  assert.equal(search([1, 2, 3], []), 0);
  assert.equal(search([], []), 0);
});

test('a sub longer than the sequence is never found', () => {
  assert.equal(search([1, 2], [1, 2, 3]), -1);
});

test('search compares with ===, so NaN never matches', () => {
  assert.equal(search([1, NaN, 2], [NaN]), -1);
  assert.equal(search(['a', 'b'], ['b']), 1);
});
