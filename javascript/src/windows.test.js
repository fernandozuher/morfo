import test from 'node:test';
import assert from 'node:assert/strict';
import { windows } from './windows.js';

test('windows slides by one', () => {
  assert.deepEqual(
    [...windows([1, 2, 3, 4], 2)],
    [
      [1, 2],
      [2, 3],
      [3, 4],
    ],
  );
});

test('there are length - n + 1 of them, each exactly n long', () => {
  const runs = [...windows([1, 2, 3, 4, 5], 3)];
  assert.equal(runs.length, 3);
  assert.ok(runs.every((run) => run.length === 3));
});

test('an n above the length yields nothing, never a short run', () => {
  assert.deepEqual([...windows([1, 2], 3)], []);
  assert.deepEqual([...windows([1, 2], 2)], [[1, 2]]);
});

test('empty input yields nothing', () => {
  assert.deepEqual([...windows([], 2)], []);
});

test('each window is a fresh array', () => {
  const runs = [...windows([1, 2, 3], 2)];
  runs[0][1] = 99;
  assert.deepEqual(runs[1], [2, 3]);
});

test('windows does not modify the input', () => {
  const values = [1, 2, 3];
  [...windows(values, 2)];
  assert.deepEqual(values, [1, 2, 3]);
});

test('an n below 1 or with a fraction is a RangeError at the call', () => {
  assert.throws(() => windows([1, 2], 0), RangeError);
  assert.throws(() => windows([1, 2], 1.5), RangeError);
});
