import test from 'node:test';
import assert from 'node:assert/strict';
import { chunk } from './chunk.js';

test('chunk cuts into blocks that do not overlap', () => {
  assert.deepEqual(
    [...chunk([1, 2, 3, 4], 2)],
    [
      [1, 2],
      [3, 4],
    ],
  );
});

test('the last block is short where the length does not divide', () => {
  assert.deepEqual([...chunk([1, 2, 3, 4, 5], 2)], [[1, 2], [3, 4], [5]]);
});

test('an n above the length gives one short block', () => {
  assert.deepEqual([...chunk([1, 2], 5)], [[1, 2]]);
});

test('empty input yields nothing', () => {
  assert.deepEqual([...chunk([], 3)], []);
});

test('n of 1 gives one block per element', () => {
  assert.deepEqual([...chunk([1, 2], 1)], [[1], [2]]);
});

test('each block is a fresh array, so collecting is safe', () => {
  const blocks = [...chunk([1, 2, 3, 4], 2)];
  assert.notEqual(blocks[0], blocks[1]);
  blocks[0][0] = 99;
  assert.deepEqual(blocks[1], [3, 4]);
});

test('chunk does not modify the input', () => {
  const values = [1, 2, 3];
  [...chunk(values, 2)];
  assert.deepEqual(values, [1, 2, 3]);
});

test('an n below 1 or with a fraction is a RangeError at the call', () => {
  assert.throws(() => chunk([1, 2], 0), RangeError);
  assert.throws(() => chunk([1, 2], -1), RangeError);
  assert.throws(() => chunk([1, 2], 1.5), RangeError);
});

test('chunk is lazy', () => {
  let pulled = 0;
  const counted = {
    get length() {
      return 6;
    },
    slice(from, to) {
      pulled++;
      return [from, to];
    },
  };
  const blocks = chunk(counted, 2);
  blocks.next();
  assert.equal(pulled, 1);
});
