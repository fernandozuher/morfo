// search.md, what the shared table cannot reach: NaN and -0, other element types,
// array-likes as long as an array can be, and the midpoint.
import test from 'node:test';
import assert from 'node:assert/strict';
import { binarySearch, lowerBound, search, upperBound } from '../src/index.ts';
import { arraysOver, numeric, untyped } from './support.ts';

// An array-like whose element at i is i, as long as a length can be.
const enormous = (length: any) =>
  new Proxy(
    {},
    {
      get: (_, key) => (key === 'length' ? length : Number(key)),
    },
  );

test('lowerBound and upperBound: empty input is 0, above everything is n', () => {
  assert.equal(lowerBound([], 1), 0);
  assert.equal(upperBound([], 1), 0);
  assert.equal(lowerBound([1, 2], 3), 2);
  assert.equal(upperBound([1, 2], 3), 2);
  assert.equal(lowerBound([1, 2], 0), 0);
  assert.equal(upperBound([1, 2], 0), 0);
});

test('lowerBound and upperBound: the run of equal elements lies between them', () => {
  const values = [1, 2, 2, 2, 3];
  assert.equal(lowerBound(values, 2), 1);
  assert.equal(upperBound(values, 2), 4);
});

test('lowerBound and upperBound: agree with a linear reference over every sorted array', () => {
  for (const unsorted of arraysOver([0, 1, 2, 3], 6)) {
    const values = [...unsorted].sort(numeric);
    for (let x = -1; x <= 4; x++) {
      const firstNotLess = values.findIndex((v) => !(v < x));
      const firstGreater = values.findIndex((v) => v > x);
      const n = values.length;
      assert.equal(lowerBound(values, x), firstNotLess < 0 ? n : firstNotLess);
      assert.equal(upperBound(values, x), firstGreater < 0 ? n : firstGreater);
    }
  }
});

test('lowerBound and upperBound: 0 and -0 are one value', () => {
  assert.equal(lowerBound([-1, 0, 1], -0), 1);
  assert.equal(upperBound([-1, -0, 1], 0), 2);
});

test('lowerBound and upperBound: the infinities', () => {
  const values = [-Infinity, 0, Infinity];
  assert.equal(lowerBound(values, -Infinity), 0);
  assert.equal(upperBound(values, -Infinity), 1);
  assert.equal(lowerBound(values, Infinity), 2);
  assert.equal(upperBound(values, Infinity), 3);
});

test('lowerBound and upperBound: strings, bigints and a typed array, by < and <=', () => {
  assert.equal(lowerBound(['a', 'c'], 'b'), 1);
  assert.equal(upperBound(['a', 'c'], 'c'), 2);
  assert.equal(lowerBound([1n, 3n], 2n), 1);
  assert.equal(untyped(lowerBound)(new Int32Array([1, 3]), 2), 1);
  assert.equal(untyped(upperBound)(new Int32Array([1, 3]), 3), 2);
});

test('lowerBound and upperBound: an unsorted array or a NaN gives some index in [0, n], never a crash', () => {
  for (const values of arraysOver([2, 0, 1, NaN], 5)) {
    for (const x of [0, 1, NaN]) {
      for (const f of [lowerBound, upperBound]) {
        const at = f(values, x);
        assert.ok(Number.isInteger(at) && at >= 0 && at <= values.length);
      }
    }
  }
});

test('lowerBound and upperBound: the midpoint holds past 2^31, as `>> 1` would not', () => {
  const n = Number.MAX_SAFE_INTEGER;
  for (const x of [0, 2 ** 31, 2 ** 40 + 5, 2 ** 52 + 3, n - 1]) {
    assert.equal(untyped(lowerBound)(enormous(n), x), x);
    assert.equal(untyped(upperBound)(enormous(n), x), x + 1);
  }
  assert.equal(untyped(lowerBound)(enormous(n), n), n);
  assert.equal(untyped(upperBound)(enormous(n), n), n);
});

test('lowerBound and upperBound: leave the array alone', () => {
  const values = Object.freeze([1, 2, 3]);
  assert.equal(lowerBound(values, 2), 1);
  assert.equal(upperBound(values, 2), 2);
});

test('binarySearch: answers a boolean', () => {
  assert.strictEqual(binarySearch([1, 2], 1), true);
  assert.strictEqual(binarySearch([1, 2], 3), false);
  assert.strictEqual(binarySearch([], 1), false);
  assert.strictEqual(binarySearch([1, 3], 2), false);
  assert.strictEqual(binarySearch([1, 3], 0), false);
});

test('binarySearch: === on the element found, so NaN is never found and 0 finds -0', () => {
  assert.strictEqual(binarySearch([NaN], NaN), false);
  assert.strictEqual(binarySearch([1, NaN], NaN), false);
  assert.strictEqual(binarySearch([0], -0), true);
  assert.strictEqual(binarySearch([-0], 0), true);
});

test('binarySearch: agrees with includes over every sorted array', () => {
  for (const unsorted of arraysOver([0, 1, 2], 6)) {
    const values = [...unsorted].sort(numeric);
    for (let x = -1; x <= 3; x++) {
      assert.strictEqual(binarySearch(values, x), values.includes(x));
    }
  }
});

test('binarySearch: an unsorted array gives some boolean, never a crash', () => {
  for (const values of arraysOver([2, 0, 1], 5)) {
    assert.equal(typeof binarySearch(values, 1), 'boolean');
  }
});

test('binarySearch: strings, bigints, and the far end of a very long array-like', () => {
  assert.equal(binarySearch(['a', 'b'], 'b'), true);
  assert.equal(binarySearch([1n, 2n], 2n), true);
  const n = Number.MAX_SAFE_INTEGER;
  assert.equal(untyped(binarySearch)(enormous(n), n - 1), true);
  assert.equal(untyped(binarySearch)(enormous(n), n), false);
  assert.equal(untyped(binarySearch)(enormous(n), 1.5), false);
});

test('search: the empty sub is found at 0, a longer one never', () => {
  assert.equal(search([1, 2], []), 0);
  assert.equal(search([], []), 0);
  assert.equal(search([1], [1, 2]), -1);
  assert.equal(search([], [1]), -1);
});

test('search: the first occurrence, as a contiguous run', () => {
  assert.equal(search([1, 2, 1, 2], [1, 2]), 0);
  assert.equal(search([0, 1, 2, 1, 2], [1, 2]), 1);
  assert.equal(search([1, 3, 2], [1, 2]), -1);
  assert.equal(search([1, 1, 2], [1, 2]), 1);
  assert.equal(search([1, 2], [1, 2]), 0);
});

test('search: === on the elements, so NaN never matches and 0 matches -0', () => {
  assert.equal(search([NaN, 1], [NaN]), -1);
  assert.equal(search([0], [-0]), 0);
  assert.equal(search(untyped([1, '1']), untyped(['1'])), 1);
});

test('search: objects by identity, and text is not joined', () => {
  const a = {};
  assert.equal(search([{}, a], [a]), 1);
  assert.equal(search(['a,b', 'c'], ['a', 'b']), -1);
  assert.equal(search(['ab', 'c'], ['a', 'bc']), -1);
});

test('search: agrees with a nested-loop reference over every small pair', () => {
  const contains = (values: any, sub: any, i: any) =>
    sub.every((v: any, j: any) => values[i + j] === v);
  for (const values of arraysOver([0, 1], 7)) {
    for (const sub of arraysOver([0, 1], 3)) {
      let expected = -1;
      for (let i = 0; i + sub.length <= values.length; i++) {
        if (contains(values, sub, i)) {
          expected = i;
          break;
        }
      }
      assert.equal(search(values, sub), expected);
    }
  }
});

test('search: strings and typed arrays index the same way', () => {
  assert.equal(untyped(search)('hello', 'll'), 2);
  assert.equal(untyped(search)(new Int32Array([1, 2]), new Int32Array([2])), 1);
});

test('search: leaves both inputs alone', () => {
  const values = Object.freeze([1, 2]);
  const sub = Object.freeze([2]);
  assert.equal(search(values, sub), 1);
});
