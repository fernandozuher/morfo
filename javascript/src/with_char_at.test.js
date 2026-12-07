import test from 'node:test';
import assert from 'node:assert/strict';
import { withCharAt } from './with_char_at.js';

test('withCharAt replaces one character', () => {
  assert.equal(withCharAt('abc', 0, 'X'), 'Xbc');
  assert.equal(withCharAt('abc', 1, 'X'), 'aXc');
  assert.equal(withCharAt('abc', 2, 'X'), 'abX');
});

test('the original is never modified', () => {
  const s = 'abc';
  withCharAt(s, 0, 'X');
  assert.equal(s, 'abc');
});

test('the index counts code points, not code units', () => {
  // The slice sandwich indexes code units and cuts the emoji in half.
  assert.equal(withCharAt('\u{1F600}bc', 1, 'X'), '\u{1F600}Xc');
  assert.equal(withCharAt('\u{1F600}bc', 0, 'X'), 'Xbc');
});

test('the replacement may itself be a non-BMP character', () => {
  assert.equal(withCharAt('abc', 1, '\u{1F600}'), 'a\u{1F600}c');
});

test('a negative index is a RangeError, never counted from the end', () => {
  assert.throws(() => withCharAt('abc', -1, 'X'), RangeError);
});

test('an index past the end is a RangeError', () => {
  assert.throws(() => withCharAt('abc', 3, 'X'), RangeError);
  assert.throws(() => withCharAt('', 0, 'X'), RangeError);
  assert.throws(() => withCharAt('\u{1F600}', 1, 'X'), RangeError);
});

test('a fractional index is a RangeError', () => {
  assert.throws(() => withCharAt('abc', 1.5, 'X'), RangeError);
});

test('a replacement that is not exactly one character is a RangeError', () => {
  assert.throws(() => withCharAt('abc', 0, ''), RangeError);
  assert.throws(() => withCharAt('abc', 0, 'XY'), RangeError);
});
