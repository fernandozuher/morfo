import test from 'node:test';
import assert from 'node:assert/strict';
import { isSorted } from './is_sorted.js';

test('isSorted is non-strict: equal neighbours are sorted', () => {
  assert.equal(isSorted([1, 2, 2, 3]), true);
  assert.equal(isSorted([2, 2, 2]), true);
});

test('isSorted reports a pair out of order', () => {
  assert.equal(isSorted([1, 3, 2]), false);
  assert.equal(isSorted([2, 1]), false);
});

test('empty and single-element input are sorted', () => {
  assert.equal(isSorted([]), true);
  assert.equal(isSorted([7]), true);
});

test('a NaN neighbour makes the sequence unsorted', () => {
  assert.equal(isSorted([1, NaN, 3]), false);
  assert.equal(isSorted([NaN]), true);
});

test('isSorted returns at the first pair out of order', () => {
  let read = 0;
  function* counted() {
    for (const value of [3, 1, 5, 7]) {
      read++;
      yield value;
    }
  }
  assert.equal(isSorted(counted()), false);
  assert.equal(read, 2);
});

test('isSorted consumes any iterable, not only arrays', () => {
  assert.equal(isSorted(new Set([1, 2, 3])), true);
  assert.equal(isSorted('abc'), true);
  assert.equal(isSorted('bac'), false);
});

test('with a comparator, isSorted asks the order that comparator sorts into', () => {
  const descending = (a, b) => b - a;
  assert.equal(isSorted([3, 2, 1], descending), true);
  assert.equal(isSorted([3, 3, 1], descending), true);
  assert.equal(isSorted([1, 2, 3], descending), false);
  assert.equal(isSorted([], descending), true);
  assert.equal(isSorted([7], descending), true);
});

test('the comparator is handed (previous, value), and zero is sorted', () => {
  const seen = [];
  const cmp = (a, b) => {
    seen.push([a, b]);
    return 0;
  };
  assert.equal(isSorted([1, 2, 3], cmp), true);
  assert.deepEqual(seen, [
    [1, 2],
    [2, 3],
  ]);
});

test('a comparator answering NaN counts as zero, as sort() reads it', () => {
  assert.equal(
    isSorted([1, 2], () => NaN),
    true,
  );
});

test('the comparator orders what < cannot: objects by a field', () => {
  const byAge = (a, b) => a.age - b.age;
  assert.equal(isSorted([{ age: 3 }, { age: 5 }], byAge), true);
  assert.equal(isSorted([{ age: 5 }, { age: 3 }], byAge), false);
});

test('with a comparator, isSorted reads a generator once and exits early', () => {
  let read = 0;
  function* counted() {
    for (const value of [9, 5, 7, 1]) {
      read++;
      yield value;
    }
  }
  assert.equal(
    isSorted(counted(), (a, b) => b - a),
    false,
  );
  assert.equal(read, 3);
});

test('isSorted with a comparator agrees with sorting a copy, over random arrays', () => {
  const cmp = (a, b) => b - a;
  for (let round = 0; round < 500; round++) {
    const values = Array.from({ length: round % 7 }, () =>
      Math.floor(Math.random() * 4),
    );
    const sorted = [...values].sort(cmp);
    assert.equal(
      isSorted(values, cmp),
      values.every((v, i) => v === sorted[i]),
      `values = ${values}`,
    );
  }
});
