import test from 'node:test';
import assert from 'node:assert/strict';
import { nthElement, introselect } from './nth_element.js';

const ascending = (a, b) => (a < b ? -1 : a > b ? 1 : 0);

function checkSelected(values, k, original) {
  const sorted = [...original].sort(ascending);
  assert.equal(values[k], sorted[k]);
  for (let i = 0; i < k; i++) assert.ok(!(values[k] < values[i]));
  for (let i = k + 1; i < values.length; i++)
    assert.ok(!(values[i] < values[k]));
  assert.deepEqual([...values].sort(ascending), sorted, 'a permutation');
}

test('nthElement returns the k-th smallest and places it', () => {
  const values = [7, 2, 9, 4, 1];
  assert.equal(nthElement(values, 2), 4);
  assert.equal(values[2], 4);
  checkSelected(values, 2, [7, 2, 9, 4, 1]);
});

test('numbers are ordered as numbers, never as strings', () => {
  const values = [10, 9, 1, 100, 25];
  assert.equal(nthElement(values, 1), 9);
  assert.equal(nthElement([10, 9, 1, 100, 25], 4), 100);
});

test('the ends and a single element', () => {
  assert.equal(nthElement([5, 3, 8], 0), 3);
  assert.equal(nthElement([5, 3, 8], 2), 8);
  assert.equal(nthElement([42], 0), 42);
});

test('k out of range, or not an integer, is a RangeError', () => {
  assert.throws(() => nthElement([], 0), RangeError);
  assert.throws(() => nthElement([1, 2], 2), RangeError);
  assert.throws(() => nthElement([1, 2], -1), RangeError);
  assert.throws(() => nthElement([1, 2], 0.5), RangeError);
  assert.throws(() => nthElement([1, 2], NaN), RangeError);
});

test('strings follow <', () => {
  assert.equal(nthElement(['pear', 'fig', 'apple', 'kiwi'], 1), 'fig');
});

test('nthElement agrees with a sorted copy over many random arrays', () => {
  for (let t = 0; t < 2000; t++) {
    const n = 1 + Math.floor(Math.random() * 60);
    // Few distinct values on some, so the equal band is exercised.
    const spread = t % 3 === 0 ? 4 : 1000;
    const original = Array.from({ length: n }, () =>
      Math.floor(Math.random() * spread - spread / 2),
    );
    const k = Math.floor(Math.random() * n);
    const values = [...original];
    assert.equal(nthElement(values, k), [...original].sort(ascending)[k]);
    checkSelected(values, k, original);
  }
});

test('sorted, reversed, constant and organ-pipe inputs', () => {
  const n = 1001;
  const shapes = [
    Array.from({ length: n }, (_, i) => i),
    Array.from({ length: n }, (_, i) => n - i),
    Array.from({ length: n }, () => 7),
    Array.from({ length: n }, (_, i) => Math.min(i, n - i)),
  ];
  for (const original of shapes) {
    for (const k of [0, 1, n >> 1, n - 2, n - 1]) {
      const values = [...original];
      nthElement(values, k);
      checkSelected(values, k, original);
    }
  }
});

test('the heapsort fallback selects correctly once the depth runs out', () => {
  for (let t = 0; t < 300; t++) {
    const n = 1 + Math.floor(Math.random() * 80);
    const original = Array.from({ length: n }, () =>
      Math.floor(Math.random() * 50),
    );
    const k = Math.floor(Math.random() * n);
    for (const depth of [0, 1, 2]) {
      const values = [...original];
      introselect(values, k, depth);
      checkSelected(values, k, original);
    }
  }
  // With no depth at all, the whole range is heapsorted.
  const values = [5, 3, 9, 1, 7, 3];
  introselect(values, 2, 0);
  assert.deepEqual(values, [1, 3, 3, 5, 7, 9]);
});
