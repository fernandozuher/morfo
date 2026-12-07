import test from 'node:test';
import assert from 'node:assert/strict';
import { minMax } from './min_max.js';

test('minMax returns the smallest and the largest', () => {
  assert.deepEqual(minMax([3, 1, 2]), [1, 3]);
  assert.deepEqual(minMax([-5, 10, 0, 7]), [-5, 10]);
  assert.deepEqual(minMax(['pear', 'apple', 'zoo']), ['apple', 'zoo']);
  assert.deepEqual(minMax([3n, -2n, 9n]), [-2n, 9n]);
});

test('a single element is both', () => {
  assert.deepEqual(minMax([4]), [4, 4]);
});

test('ties go to the first of the equal smallest and largest', () => {
  const a = { v: 1, id: 'a' };
  const b = { v: 9, id: 'b' };
  const c = { v: 1, id: 'c' };
  const d = { v: 9, id: 'd' };
  const valueOf = function () {
    return this.v;
  };
  for (const o of [a, b, c, d]) o.valueOf = valueOf;
  const [lo, hi] = minMax([a, b, c, d]);
  assert.equal(lo, a);
  assert.equal(hi, b);
});

test('one pass, so a generator works', () => {
  function* gen() {
    yield 5;
    yield 2;
    yield 8;
  }
  assert.deepEqual(minMax(gen()), [2, 8]);
  assert.deepEqual(minMax(new Set([4, 6, 1])), [1, 6]);
});

test('empty input throws RangeError, as max and min do', () => {
  assert.throws(() => minMax([]), RangeError);
  assert.throws(() => minMax([]), /empty input/);
});

test('any length works, where the spread throws', () => {
  const values = Array.from(
    { length: 300_000 },
    (_, i) => (i * 7919) % 300_000,
  );
  assert.deepEqual(minMax(values), [0, 299_999]);
});

test('a NaN is both answers, wherever it stands', () => {
  for (const values of [
    [NaN, 1, 3],
    [1, NaN, 3],
    [1, 3, NaN],
    [3, NaN, 1, NaN],
    [NaN],
  ]) {
    const [lo, hi] = minMax(values);
    assert.ok(Number.isNaN(lo) && Number.isNaN(hi), String(values));
  }
});

test('minMax agrees with min and max over random arrays', () => {
  for (let t = 0; t < 200; t++) {
    const n = 1 + (t % 50);
    const values = Array.from({ length: n }, () =>
      Math.floor(Math.random() * 100 - 50),
    );
    assert.deepEqual(minMax(values), [
      Math.min(...values),
      Math.max(...values),
    ]);
  }
});
