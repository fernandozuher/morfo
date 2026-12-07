import test from 'node:test';
import assert from 'node:assert/strict';
import { prevPermutation } from './prev_permutation.js';
import { nextPermutation } from './next_permutation.js';

test('prevPermutation steps to the previous arrangement', () => {
  const values = [2, 1, 3];
  assert.equal(prevPermutation(values), true);
  assert.deepEqual(values, [1, 3, 2]);
  assert.equal(prevPermutation(values), true);
  assert.deepEqual(values, [1, 2, 3]);
});

test('the do-while walks every arrangement backwards', () => {
  const values = [3, 2, 1];
  const seen = [];
  do {
    seen.push(values.join(''));
  } while (prevPermutation(values));
  assert.deepEqual(seen, ['321', '312', '231', '213', '132', '123']);
  assert.deepEqual(values, [3, 2, 1], 'wrapped back to descending');
});

test('an ascending sequence wraps around and reports false', () => {
  const values = [1, 2, 3];
  assert.equal(prevPermutation(values), false);
  assert.deepEqual(values, [3, 2, 1]);
});

test('empty and single-element input report false, untouched', () => {
  const one = [7];
  assert.equal(prevPermutation(one), false);
  assert.deepEqual(one, [7]);
  const none = [];
  assert.equal(prevPermutation(none), false);
  assert.deepEqual(none, []);
});

test('duplicates are visited once each', () => {
  const values = [2, 1, 1];
  const seen = [];
  do {
    seen.push(values.join(''));
  } while (prevPermutation(values));
  assert.deepEqual(seen, ['211', '121', '112']);
});

test('prev undoes next from any arrangement', () => {
  const values = [1, 4, 2, 3];
  const before = [...values];
  assert.equal(nextPermutation(values), true);
  assert.equal(prevPermutation(values), true);
  assert.deepEqual(values, before);
});
