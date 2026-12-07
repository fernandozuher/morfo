import test from 'node:test';
import assert from 'node:assert/strict';
import { zipLongest } from './zip_longest.js';

test('zipLongest pairs until the longer side ends, filling the shorter', () => {
  assert.deepEqual(zipLongest([1, 2, 3], [4, 5], 0), [
    [1, 4],
    [2, 5],
    [3, 0],
  ]);
  assert.deepEqual(zipLongest([1], [4, 5, 6], 0), [
    [1, 4],
    [0, 5],
    [0, 6],
  ]);
});

test('fill defaults to undefined', () => {
  assert.deepEqual(zipLongest([1, 2], [3]), [
    [1, 3],
    [2, undefined],
  ]);
});

test('equal lengths need no fill', () => {
  assert.deepEqual(zipLongest([1, 2], [3, 4], 0), [
    [1, 3],
    [2, 4],
  ]);
});

test('both empty give an empty array', () => {
  assert.deepEqual(zipLongest([], [], 0), []);
});

test('a real null or undefined in the data is kept, not filled', () => {
  assert.deepEqual(zipLongest([null, undefined], [1, 2], 0), [
    [null, 1],
    [undefined, 2],
  ]);
});

test('zipLongest reads any iterable, never past its end', () => {
  let nexts = 0;
  const short = {
    [Symbol.iterator]() {
      let i = 0;
      return {
        next() {
          nexts++;
          return i < 1
            ? { value: i++, done: false }
            : { value: undefined, done: true };
        },
      };
    },
  };
  assert.deepEqual(zipLongest(short, new Set(['a', 'b', 'c']), '-'), [
    [0, 'a'],
    ['-', 'b'],
    ['-', 'c'],
  ]);
  assert.equal(nexts, 2);
});

test('zipLongest agrees with an index loop over random lengths', () => {
  for (let round = 0; round < 200; round++) {
    const a = Array.from({ length: round % 6 }, (_, i) => i);
    const b = Array.from({ length: (round * 5) % 7 }, (_, i) => 10 + i);
    const expected = Array.from(
      { length: Math.max(a.length, b.length) },
      (_, i) => [i < a.length ? a[i] : -1, i < b.length ? b[i] : -1],
    );
    assert.deepEqual(zipLongest(a, b, -1), expected);
  }
});
