import test from 'node:test';
import assert from 'node:assert/strict';
import { choice } from './choice.js';

test('choice returns an element of the input', () => {
  const values = [3, 1, 2];
  for (let i = 0; i < 100; i++) {
    assert.ok(values.includes(choice(values)));
  }
});

test('a single element is always chosen', () => {
  assert.equal(choice(['only']), 'only');
});

test('choice is uniform over the positions, duplicates included', () => {
  const values = ['a', 'a', 'b', 'c'];
  const seen = new Map();
  const draws = 40000;
  for (let i = 0; i < draws; i++) {
    const v = choice(values);
    seen.set(v, (seen.get(v) ?? 0) + 1);
  }
  // a: 1/2, b: 1/4, c: 1/4, each within a wide margin
  assert.ok(Math.abs(seen.get('a') / draws - 0.5) < 0.02);
  assert.ok(Math.abs(seen.get('b') / draws - 0.25) < 0.02);
  assert.ok(Math.abs(seen.get('c') / draws - 0.25) < 0.02);
});

test('empty input is a RangeError', () => {
  assert.throws(() => choice([]), RangeError);
});

test('choice never modifies the input and takes array-likes', () => {
  const values = [1, 2, 3];
  choice(values);
  assert.deepEqual(values, [1, 2, 3]);
  assert.ok('xyz'.includes(choice('xyz')));
  assert.ok([4, 5].includes(choice(new Int32Array([4, 5]))));
});
