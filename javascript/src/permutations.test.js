import test from 'node:test';
import assert from 'node:assert/strict';
import { permutations } from './permutations.js';

test('permutations yields every ordering, lexicographic by position', () => {
  assert.deepEqual(
    [...permutations([1, 2, 3])].map((p) => p.join('')),
    ['123', '132', '213', '231', '312', '321'],
  );
});

test('r selects ordered r-tuples', () => {
  assert.deepEqual(
    [...permutations(['a', 'b', 'c'], 2)].map((p) => p.join('')),
    ['ab', 'ac', 'ba', 'bc', 'ca', 'cb'],
  );
});

test('r defaults to the length', () => {
  assert.equal([...permutations([1, 2, 3, 4])].length, 24);
  assert.equal([...permutations([1, 2, 3, 4], 2)].length, 12);
});

test('r of 0 yields exactly one empty selection', () => {
  assert.deepEqual([...permutations([1, 2, 3], 0)], [[]]);
  assert.deepEqual([...permutations([])], [[]]);
});

test('an r above the length yields nothing, and is not an error', () => {
  assert.deepEqual([...permutations([1, 2], 3)], []);
});

test('a negative or fractional r is a RangeError at the call', () => {
  assert.throws(() => permutations([1, 2], -1), RangeError);
  assert.throws(() => permutations([1, 2], 1.5), RangeError);
});

test('selections are by position, so duplicates repeat', () => {
  assert.deepEqual(
    [...permutations(['a', 'a'])].map((p) => p.join('')),
    ['aa', 'aa'],
  );
});

test('each item is a fresh array, so collecting is safe', () => {
  const all = [...permutations([1, 2, 3])];
  assert.equal(new Set(all).size, 6);
  all[0][0] = 99;
  assert.deepEqual(all[1], [1, 3, 2]);
});

test('the input is neither sorted nor modified', () => {
  const values = [3, 1, 2];
  const all = [...permutations(values)];
  assert.deepEqual(all[0], [3, 1, 2]);
  assert.deepEqual(values, [3, 1, 2]);
});

test('permutations is lazy', () => {
  const all = permutations(Array.from({ length: 30 }, (_, i) => i));
  // 30! orderings; the first three must arrive at once.
  assert.equal(all.next().value[0], 0);
  assert.deepEqual(all.next().value.slice(28), [29, 28]);
  assert.deepEqual(all.next().value.slice(27), [28, 27, 29]);
});
