import assert from 'node:assert/strict';
import { test } from 'node:test';
import { sum } from './sum.ts';

test('whole numbers', () => {
  assert.equal(sum([1, 2, 3]), 6);
  assert.equal(sum([5, -3, 2]), 4);
  assert.equal(sum([]), 0);
  assert.equal(sum([5]), 5);
});

test('fractions are summed exactly', () => {
  assert.equal(sum([0.1, 0.2, 0.3]), 0.6);
  assert.equal(sum([1e100, 1, -1e100]), 1);
  assert.equal(sum([1, 1.1102230246251565e-16, 1e-30]), 1.0000000000000002);
});

test('a total leaving the safe range is still exact', () => {
  assert.equal(sum([Number.MAX_SAFE_INTEGER, 2, -2]), Number.MAX_SAFE_INTEGER);
});

test('infinities and NaN', () => {
  assert.equal(sum([Infinity, 1]), Infinity);
  assert.ok(Number.isNaN(sum([Infinity, -Infinity])));
  assert.ok(Number.isNaN(sum([NaN, 1])));
  assert.equal(sum([1e308, 1e308, -1e308]), Infinity);
});

test('any iterable', () => {
  function* gen() {
    yield 0.1;
    yield 0.2;
    yield 0.3;
  }
  assert.equal(sum(gen()), 0.6);
});
