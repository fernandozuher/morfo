import test from 'node:test';
import assert from 'node:assert/strict';
import { countSubstring } from './count_substring.js';

test('countSubstring counts occurrences', () => {
  assert.equal(countSubstring('banana', 'an'), 2);
  assert.equal(countSubstring('banana', 'a'), 3);
  assert.equal(countSubstring('banana', 'x'), 0);
});

test('occurrences never overlap', () => {
  assert.equal(countSubstring('aaa', 'aa'), 1);
  assert.equal(countSubstring('aaaa', 'aa'), 2);
});

test('an empty sub is 0, not the length plus one', () => {
  assert.equal(countSubstring('abc', ''), 0);
  assert.equal(countSubstring('', ''), 0);
});

test('a sub longer than the string is 0', () => {
  assert.equal(countSubstring('ab', 'abc'), 0);
  assert.equal(countSubstring('', 'a'), 0);
});

test('the sub is text, never a pattern', () => {
  // `s.match(new RegExp(sub, 'g'))` counts every character for '.'.
  assert.equal(countSubstring('a.b.c', '.'), 2);
  assert.equal(countSubstring('f(x) + f(y)', 'f('), 2);
});

test('a whole-string match counts once', () => {
  assert.equal(countSubstring('abc', 'abc'), 1);
});
