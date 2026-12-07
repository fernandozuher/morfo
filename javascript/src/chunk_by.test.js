import test from 'node:test';
import assert from 'node:assert/strict';
import { chunkBy } from './chunk_by.js';

const parity = (x) => x % 2;
const sameParity = (a, b) => parity(a) === parity(b);

test('chunkBy cuts the sequence into its runs', () => {
  assert.deepEqual(
    [...chunkBy([1, 1, 2, 3, 3], (a, b) => a === b)],
    [[1, 1], [2], [3, 3]],
  );
  assert.deepEqual(
    [...chunkBy([3, 1, 4, 1, 5, 9, 2, 6], sameParity)],
    [[3, 1], [4], [1, 5, 9], [2, 6]],
  );
});

test('the predicate is binary, on two neighbours, not a key', () => {
  // runs that keep rising: compares each element with the one before it
  assert.deepEqual(
    [...chunkBy([1, 2, 5, 3, 4, 0], (a, b) => b > a)],
    [[1, 2, 5], [3, 4], [0]],
  );
});

test('the predicate is called n - 1 times, once per pair, in order', () => {
  const seen = [];
  [
    ...chunkBy([1, 2, 3, 4], (a, b) => {
      seen.push([a, b]);
      return true;
    }),
  ];
  assert.deepEqual(seen, [
    [1, 2],
    [2, 3],
    [3, 4],
  ]);
});

test('empty input yields no runs, one element one run', () => {
  assert.deepEqual([...chunkBy([], sameParity)], []);
  assert.deepEqual([...chunkBy([7], sameParity)], [[7]]);
});

test('runs keep the input order, and the last run is never dropped', () => {
  assert.deepEqual([...chunkBy([2, 4, 1], sameParity)], [[2, 4], [1]]);
});

test('each run is a fresh array', () => {
  const runs = [...chunkBy([1, 2], () => false)];
  runs[0][0] = 99;
  assert.deepEqual(runs[1], [2]);
});

test('chunkBy is lazy and reads any iterable', () => {
  let pulled = 0;
  function* naturals() {
    for (let i = 0; ; i++) {
      pulled++;
      yield i;
    }
  }
  const runs = chunkBy(
    naturals(),
    (a, b) => Math.floor(a / 3) === Math.floor(b / 3),
  );
  assert.deepEqual(runs.next().value, [0, 1, 2]);
  assert.equal(pulled, 4);
});

test('chunkBy agrees with a hand-written loop over random arrays', () => {
  for (let round = 0; round < 500; round++) {
    const values = Array.from({ length: round % 13 }, () =>
      Math.floor(Math.random() * 3),
    );
    const expected = [];
    for (const v of values) {
      const last = expected.at(-1);
      if (last && last.at(-1) === v) last.push(v);
      else expected.push([v]);
    }
    assert.deepEqual([...chunkBy(values, (a, b) => a === b)], expected);
  }
});
