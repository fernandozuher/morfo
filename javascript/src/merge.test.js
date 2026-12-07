import test from 'node:test';
import assert from 'node:assert/strict';
import { merge } from './merge.js';

test('merge interleaves two sorted arrays into one', () => {
  assert.deepEqual(merge([1, 4, 6], [2, 3, 5]), [1, 2, 3, 4, 5, 6]);
});

test('merge orders numbers as numbers, never as text', () => {
  assert.deepEqual(merge([1, 10], [2, 9]), [1, 2, 9, 10]);
});

test('merge orders strings by <', () => {
  assert.deepEqual(merge(['apple', 'pear'], ['fig']), ['apple', 'fig', 'pear']);
});

test('an empty side gives the other one back', () => {
  assert.deepEqual(merge([], [1, 2]), [1, 2]);
  assert.deepEqual(merge([1, 2], []), [1, 2]);
  assert.deepEqual(merge([], []), []);
});

test('merge is stable: of equal elements, the one from a comes first', () => {
  const item = (v, from) => ({ v, from, valueOf: () => v });
  const merged = merge(
    [item(1, 'a'), item(2, 'a'), item(2, 'a')],
    [item(2, 'b'), item(3, 'b')],
  );
  assert.deepEqual(
    merged.map((x) => `${x.v}${x.from}`),
    ['1a', '2a', '2a', '2b', '3b'],
  );
});

test('merge never modifies its inputs', () => {
  const a = [1, 3];
  const b = [2];
  merge(a, b);
  assert.deepEqual(a, [1, 3]);
  assert.deepEqual(b, [2]);
});

test('merge reads any iterable, once each', () => {
  function* odds() {
    yield 1;
    yield 3;
    yield 5;
  }
  assert.deepEqual(merge(odds(), new Set([2, 4])), [1, 2, 3, 4, 5]);
  assert.deepEqual(merge('ace', 'bd'), ['a', 'b', 'c', 'd', 'e']);
});

test('unsorted input gives the same elements in some order, never a crash', () => {
  const merged = merge([3, 1], [2, 0]);
  assert.deepEqual([...merged].sort(), [0, 1, 2, 3]);
});

test('merge makes at most n + m - 1 comparisons', () => {
  let compared = 0;
  const item = (v) => ({
    valueOf: () => {
      compared++;
      return v;
    },
  });
  const a = Array.from({ length: 50 }, (_, i) => item(2 * i));
  const b = Array.from({ length: 50 }, (_, i) => item(2 * i + 1));
  merge(a, b);
  // each `<` reads both operands' valueOf
  assert.ok(compared / 2 <= 99, `${compared / 2} comparisons`);
});

test('merge agrees with concatenate-and-sort over random sorted arrays', () => {
  const byNumber = (x, y) => x - y;
  for (let round = 0; round < 500; round++) {
    const a = Array.from({ length: round % 9 }, () =>
      Math.floor(Math.random() * 10),
    ).sort(byNumber);
    const b = Array.from({ length: (round * 7) % 11 }, () =>
      Math.floor(Math.random() * 10),
    ).sort(byNumber);
    assert.deepEqual(merge(a, b), [...a, ...b].sort(byNumber), `${a} | ${b}`);
  }
});
