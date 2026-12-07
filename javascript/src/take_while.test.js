import test from 'node:test';
import assert from 'node:assert/strict';
import { takeWhile } from './take_while.js';

test('takeWhile yields the leading run', () => {
  assert.deepEqual([...takeWhile([1, 2, 3, 1], (v) => v < 3)], [1, 2]);
});

test('a run covering everything is yielded whole', () => {
  // The findIndex + slice fold answers slice(0, -1) here and drops the 3.
  assert.deepEqual([...takeWhile([1, 2, 3], () => true)], [1, 2, 3]);
});

test('a first element that fails yields nothing', () => {
  assert.deepEqual([...takeWhile([1, 2], () => false)], []);
});

test('empty input yields nothing', () => {
  assert.deepEqual([...takeWhile([], () => true)], []);
});

test('the predicate is never called past the first failure', () => {
  const seen = [];
  [
    ...takeWhile([1, 2, 3, 4], (v) => {
      seen.push(v);
      return v < 3;
    }),
  ];
  assert.deepEqual(seen, [1, 2, 3]);
});

test('takeWhile is lazy enough for an infinite source', () => {
  function* naturals() {
    for (let i = 0; ; i++) {
      yield i;
    }
  }
  assert.deepEqual([...takeWhile(naturals(), (v) => v < 4)], [0, 1, 2, 3]);
});

test('takeWhile pulls only what it is asked for', () => {
  let pulled = 0;
  function* counted() {
    for (const value of [1, 2, 3, 4]) {
      pulled++;
      yield value;
    }
  }
  const run = takeWhile(counted(), () => true);
  assert.equal(run.next().value, 1);
  assert.equal(pulled, 1);
});
