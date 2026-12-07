import test from 'node:test';
import assert from 'node:assert/strict';
import { dropWhile } from './drop_while.js';
import { takeWhile } from './take_while.js';

test('dropWhile yields from the first failing element on', () => {
  assert.deepEqual([...dropWhile([1, 2, 3, 1], (v) => v < 3)], [3, 1]);
});

test('a run covering everything leaves nothing', () => {
  // The findIndex + slice fold answers slice(-1) here — the last
  // element — where the whole sequence should be dropped.
  assert.deepEqual([...dropWhile([1, 2, 3], () => true)], []);
});

test('a first element that fails drops nothing', () => {
  assert.deepEqual([...dropWhile([1, 2], () => false)], [1, 2]);
});

test('empty input yields nothing', () => {
  assert.deepEqual([...dropWhile([], () => true)], []);
});

test('the predicate is not called once it has failed', () => {
  const seen = [];
  [
    ...dropWhile([1, 2, 3, 1], (v) => {
      seen.push(v);
      return v < 3;
    }),
  ];
  assert.deepEqual(seen, [1, 2, 3]);
});

test('takeWhile and dropWhile cover the sequence', () => {
  const values = [1, 1, 2, 0, 5];
  const predicate = (v) => v < 2;
  assert.deepEqual(
    [...takeWhile(values, predicate), ...dropWhile(values, predicate)],
    values,
  );
});

test('dropWhile works on an infinite source', () => {
  function* naturals() {
    for (let i = 0; ; i++) {
      yield i;
    }
  }
  const rest = dropWhile(naturals(), (v) => v < 3);
  assert.equal(rest.next().value, 3);
  assert.equal(rest.next().value, 4);
});
