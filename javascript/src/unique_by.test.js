import test from 'node:test';
import assert from 'node:assert/strict';
import { uniqueBy } from './unique_by.js';

test('uniqueBy collapses adjacent runs to their first element', () => {
  const values = [
    { id: 1, tag: 'a' },
    { id: 1, tag: 'b' },
    { id: 2, tag: 'c' },
  ];
  uniqueBy(values, (v) => v.id);
  assert.deepEqual(values, [
    { id: 1, tag: 'a' },
    { id: 2, tag: 'c' },
  ]);
});

test('adjacent, not distinct: a repeat out of a run survives', () => {
  const values = [1, 1, 2, 1];
  uniqueBy(values, (v) => v);
  assert.deepEqual(values, [1, 2, 1]);
});

test('uniqueBy works in place and returns the same array', () => {
  const values = [1, 1, 2];
  assert.equal(
    uniqueBy(values, (v) => v),
    values,
  );
  assert.equal(values.length, 2);
});

test('empty and single-element input come back unchanged', () => {
  assert.deepEqual(
    uniqueBy([], (v) => v),
    [],
  );
  assert.deepEqual(
    uniqueBy([7], (v) => v),
    [7],
  );
});

test('an all-equal run collapses to one element', () => {
  assert.deepEqual(
    uniqueBy([5, 5, 5, 5], (v) => v),
    [5],
  );
});

test('the key is called exactly once per element', () => {
  let calls = 0;
  uniqueBy([1, 1, 2, 3], (v) => {
    calls++;
    return v;
  });
  assert.equal(calls, 4);
});

test('keys compare by SameValueZero, as count and Map do', () => {
  assert.deepEqual(
    uniqueBy([NaN, NaN, 1], (v) => v),
    [NaN, 1],
  );
  const zeroes = [0, -0];
  uniqueBy(zeroes, (v) => v);
  assert.equal(zeroes.length, 1);
});

test('sorted by the key first, it deduplicates fully', () => {
  const values = [3, 1, 2, 1, 3];
  values.sort((a, b) => a - b);
  assert.deepEqual(
    uniqueBy(values, (v) => v),
    [1, 2, 3],
  );
});
