import test from 'node:test';
import assert from 'node:assert/strict';
import { maxBy } from './max_by.js';

test('maxBy returns the element with the largest key', () => {
  assert.equal(
    maxBy(['a', 'bbb', 'cc'], (s) => s.length),
    'bbb',
  );
  assert.deepEqual(
    maxBy([{ n: 1 }, { n: 5 }], (o) => o.n),
    { n: 5 },
  );
});

test('the first maximum wins a tie', () => {
  const first = { id: 'first', n: 5 };
  const second = { id: 'second', n: 5 };
  assert.equal(
    maxBy([first, second], (o) => o.n),
    first,
  );
});

test('empty input throws RangeError, as max does', () => {
  assert.throws(() => maxBy([], (v) => v), RangeError);
  assert.throws(() => maxBy([], (v) => v), /empty input/);
});

test('a single element is its own maximum', () => {
  assert.equal(
    maxBy([3], (v) => v),
    3,
  );
});

test('the key is computed once per element', () => {
  let calls = 0;
  maxBy([1, 2, 3, 4, 5], (v) => {
    calls++;
    return v;
  });
  assert.equal(calls, 5);
});

test('maxBy takes a key, not a comparator', () => {
  // A comparator read as a key would compare its own return values.
  assert.equal(
    maxBy([-10, 3], (v) => Math.abs(v)),
    -10,
  );
});

test('maxBy consumes any iterable, generators included', () => {
  function* values() {
    yield 'aa';
    yield 'b';
  }
  assert.equal(
    maxBy(values(), (s) => s.length),
    'aa',
  );
  assert.equal(
    maxBy(new Set([1, 9, 4]), (v) => v),
    9,
  );
});
