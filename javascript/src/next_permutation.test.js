import test from 'node:test';
import assert from 'node:assert/strict';
import { nextPermutation } from './next_permutation.js';

test('nextPermutation steps to the next arrangement', () => {
  const values = [1, 2, 3];
  assert.equal(nextPermutation(values), true);
  assert.deepEqual(values, [1, 3, 2]);
  assert.equal(nextPermutation(values), true);
  assert.deepEqual(values, [2, 1, 3]);
});

test('the do-while over every arrangement terminates', () => {
  const values = [1, 2, 3];
  const seen = [];
  do {
    seen.push(values.join(''));
  } while (nextPermutation(values));
  assert.deepEqual(seen, ['123', '132', '213', '231', '312', '321']);
  assert.deepEqual(values, [1, 2, 3], 'wrapped back to ascending');
});

test('a descending sequence wraps around and reports false', () => {
  const values = [3, 2, 1];
  assert.equal(nextPermutation(values), false);
  assert.deepEqual(values, [1, 2, 3]);
});

test('empty and single-element input report false, untouched', () => {
  const one = [7];
  assert.equal(nextPermutation(one), false);
  assert.deepEqual(one, [7]);
  const none = [];
  assert.equal(nextPermutation(none), false);
  assert.deepEqual(none, []);
});

test('duplicates are visited once each, not n! times', () => {
  const values = [1, 1, 2];
  const seen = [];
  do {
    seen.push(values.join(''));
  } while (nextPermutation(values));
  assert.deepEqual(seen, ['112', '121', '211']);
});

test('it works in place, on the caller own array', () => {
  const values = [1, 2];
  nextPermutation(values);
  assert.deepEqual(values, [2, 1]);
});

test('strings order by the host own <', () => {
  const values = ['a', 'c', 'b'];
  assert.equal(nextPermutation(values), true);
  assert.deepEqual(values, ['b', 'a', 'c']);
});
