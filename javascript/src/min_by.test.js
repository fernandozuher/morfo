import test from 'node:test';
import assert from 'node:assert/strict';
import { minBy } from './min_by.js';

test('minBy returns the element with the smallest key', () => {
  assert.equal(
    minBy(['aaa', 'b', 'cc'], (s) => s.length),
    'b',
  );
});

test('the first minimum wins a tie', () => {
  const first = { id: 'first', n: 1 };
  const second = { id: 'second', n: 1 };
  assert.equal(
    minBy([first, second], (o) => o.n),
    first,
  );
});

test('empty input throws RangeError, as min does', () => {
  assert.throws(() => minBy([], (v) => v), RangeError);
  assert.throws(() => minBy([], (v) => v), /empty input/);
});

test('a single element is its own minimum', () => {
  assert.equal(
    minBy([3], (v) => v),
    3,
  );
});

test('the key is computed once per element', () => {
  let calls = 0;
  minBy([1, 2, 3], (v) => {
    calls++;
    return v;
  });
  assert.equal(calls, 3);
});

test('minBy takes a key, not a comparator', () => {
  assert.equal(
    minBy([-1, 3], (v) => Math.abs(v)),
    -1,
  );
});

test('minBy consumes any iterable, generators included', () => {
  function* values() {
    yield 'aa';
    yield 'b';
  }
  assert.equal(
    minBy(values(), (s) => s.length),
    'b',
  );
});
