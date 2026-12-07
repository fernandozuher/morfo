import test from 'node:test';
import assert from 'node:assert/strict';
import { partition } from './partition.js';

test('partition splits into kept and rest', () => {
  const [kept, rest] = partition([1, 2, 3, 4, 5], (v) => v % 2 === 0);
  assert.deepEqual(kept, [2, 4]);
  assert.deepEqual(rest, [1, 3, 5]);
});

test('both groups keep the input order', () => {
  const [kept, rest] = partition(
    ['bb', 'a', 'ddd', 'c', 'ee'],
    (s) => s.length > 1,
  );
  assert.deepEqual(kept, ['bb', 'ddd', 'ee']);
  assert.deepEqual(rest, ['a', 'c']);
});

test('empty input gives two empty groups', () => {
  assert.deepEqual(
    partition([], () => true),
    [[], []],
  );
});

test('an all-true or all-false predicate leaves one group empty', () => {
  assert.deepEqual(
    partition([1, 2], () => true),
    [[1, 2], []],
  );
  assert.deepEqual(
    partition([1, 2], () => false),
    [[], [1, 2]],
  );
});

test('the predicate is called exactly once per element', () => {
  let calls = 0;
  partition([1, 2, 3], () => {
    calls++;
    return true;
  });
  assert.equal(calls, 3);
});

test('partition consumes a generator once', () => {
  function* values() {
    yield 1;
    yield 2;
    yield 3;
  }
  assert.deepEqual(
    partition(values(), (v) => v > 1),
    [[2, 3], [1]],
  );
});

test('partition does not modify the input', () => {
  const values = [3, 1, 2];
  partition(values, (v) => v > 1);
  assert.deepEqual(values, [3, 1, 2]);
});
