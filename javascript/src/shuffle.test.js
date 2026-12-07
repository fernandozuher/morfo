import test from 'node:test';
import assert from 'node:assert/strict';
import { shuffle } from './shuffle.js';

function withRandom(values, run) {
  const real = Math.random;
  let i = 0;
  Math.random = () => values[i++ % values.length];
  try {
    return run();
  } finally {
    Math.random = real;
  }
}

test('shuffle works in place and returns the same array', () => {
  const values = [1, 2, 3];
  assert.equal(shuffle(values), values);
});

test('shuffle keeps every element, losing and duplicating none', () => {
  const values = Array.from({ length: 50 }, (_, i) => i);
  shuffle(values);
  assert.deepEqual(
    [...values].sort((a, b) => a - b),
    Array.from({ length: 50 }, (_, i) => i),
  );
});

test('empty and single-element input come back unchanged', () => {
  assert.deepEqual(shuffle([]), []);
  assert.deepEqual(shuffle([7]), [7]);
});

test('it walks back to front, drawing from the unplaced part', () => {
  // Every draw lands on index 0.
  const values = withRandom([0], () => shuffle([1, 2, 3, 4]));
  assert.deepEqual(values, [2, 3, 4, 1]);
});

test('the draw range is [0, i], not the whole array', () => {
  // Every draw lands on i itself, so nothing moves. The classic wrong
  // shuffle draws from the whole array and would move the last element.
  const values = withRandom([0.999999], () => shuffle([1, 2, 3, 4]));
  assert.deepEqual(values, [1, 2, 3, 4]);
});

test('every permutation of three elements turns up, roughly evenly', () => {
  const counts = new Map();
  const trials = 60_000;
  for (let i = 0; i < trials; i++) {
    const key = shuffle([1, 2, 3]).join('');
    counts.set(key, (counts.get(key) ?? 0) + 1);
  }
  assert.equal(counts.size, 6);
  // Mean 10000, standard deviation ~91: this band is 20 deviations wide.
  for (const count of counts.values()) {
    assert.ok(count > 8_000 && count < 12_000, `saw ${count}`);
  }
});
