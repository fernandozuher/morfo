import test from 'node:test';
import assert from 'node:assert/strict';
import { combinations } from './combinations.js';

test('combinations yields every selection, in position order', () => {
  assert.deepEqual(
    [...combinations(['a', 'b', 'c', 'd'], 2)].map((c) => c.join('')),
    ['ab', 'ac', 'ad', 'bc', 'bd', 'cd'],
  );
});

test('there are C(n, r) of them', () => {
  assert.equal([...combinations([1, 2, 3, 4, 5], 3)].length, 10);
  assert.equal([...combinations([1, 2, 3, 4, 5], 5)].length, 1);
});

test('r of 0 yields exactly one empty selection', () => {
  assert.deepEqual([...combinations([1, 2, 3], 0)], [[]]);
  assert.deepEqual([...combinations([], 0)], [[]]);
});

test('an r above the length yields nothing, and is not an error', () => {
  assert.deepEqual([...combinations([1, 2], 3)], []);
  assert.deepEqual([...combinations([], 1)], []);
});

test('a negative or fractional r is a RangeError at the call', () => {
  assert.throws(() => combinations([1, 2], -1), RangeError);
  assert.throws(() => combinations([1, 2], 1.5), RangeError);
});

test('selections are by position, so duplicates repeat', () => {
  assert.deepEqual(
    [...combinations(['a', 'a', 'b'], 2)].map((c) => c.join('')),
    ['aa', 'ab', 'ab'],
  );
});

test('each selection is a fresh array, so collecting is safe', () => {
  const all = [...combinations([1, 2, 3], 2)];
  assert.deepEqual(all, [
    [1, 2],
    [1, 3],
    [2, 3],
  ]);
  assert.notEqual(all[0], all[1]);
});

test('the input is neither sorted nor modified', () => {
  const values = [3, 1, 2];
  assert.deepEqual(
    [...combinations(values, 2)],
    [
      [3, 1],
      [3, 2],
      [1, 2],
    ],
  );
  assert.deepEqual(values, [3, 1, 2]);
});

test('combinations is lazy', () => {
  const all = combinations(
    Array.from({ length: 40 }, (_, i) => i),
    20,
  );
  // C(40, 20) is 137 846 528 820; taking three must not enumerate them.
  assert.deepEqual(all.next().value.slice(0, 3), [0, 1, 2]);
  all.next();
  assert.deepEqual(all.next().value.slice(-1), [21]);
});
