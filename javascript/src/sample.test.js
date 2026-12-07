import test from 'node:test';
import assert from 'node:assert/strict';
import { sample } from './sample.js';

test('sample draws k elements', () => {
  assert.equal(sample([1, 2, 3, 4, 5], 3).length, 3);
  assert.deepEqual(sample([1, 2, 3], 0), []);
});

test('every drawn element comes from the input, without replacement', () => {
  const values = [1, 2, 3, 4, 5];
  for (let trial = 0; trial < 200; trial++) {
    const drawn = sample(values, 3);
    assert.equal(new Set(drawn).size, 3);
    assert.ok(drawn.every((v) => values.includes(v)));
  }
});

test('k equal to the length is a whole permutation', () => {
  const drawn = sample([1, 2, 3, 4], 4);
  assert.deepEqual([...drawn].sort(), [1, 2, 3, 4]);
});

test('the input is never reordered — the shuffle-then-slice bug', () => {
  const values = [1, 2, 3, 4, 5, 6, 7, 8];
  for (let trial = 0; trial < 100; trial++) {
    sample(values, 4);
  }
  assert.deepEqual(values, [1, 2, 3, 4, 5, 6, 7, 8]);
});

test('k out of range or with a fraction is a RangeError', () => {
  assert.throws(() => sample([1, 2, 3], -1), RangeError);
  assert.throws(() => sample([1, 2, 3], 4), RangeError);
  assert.throws(() => sample([1, 2, 3], 1.5), RangeError);
  assert.throws(() => sample([], 1), RangeError);
});

test('sampling from an empty array with k of 0 is empty', () => {
  assert.deepEqual(sample([], 0), []);
});

test('each element is drawn about equally often', () => {
  const counts = new Map();
  const trials = 40_000;
  for (let i = 0; i < trials; i++) {
    for (const value of sample([1, 2, 3, 4], 2)) {
      counts.set(value, (counts.get(value) ?? 0) + 1);
    }
  }
  assert.equal(counts.size, 4);
  // Mean 20000 of 80000 draws, standard deviation ~122.
  for (const count of counts.values()) {
    assert.ok(count > 18_000 && count < 22_000, `saw ${count}`);
  }
});
