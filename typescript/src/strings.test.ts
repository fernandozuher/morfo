import assert from 'node:assert/strict';
import { test } from 'node:test';

import { countSubstring } from './count_substring.ts';
import { reverse } from './reverse.ts';
import { withCharAt } from './with_char_at.ts';
import { splitN } from './split_n.ts';

// --- countSubstring ---------------------------------------------------

test('countSubstring counts occurrences left to right', () => {
  assert.equal(countSubstring('banana', 'an'), 2);
  assert.equal(countSubstring('hello world', 'o'), 2);
  assert.equal(countSubstring('aaaa', 'a'), 4);
});

test('countSubstring never counts an overlap', () => {
  assert.equal(countSubstring('aaa', 'aa'), 1);
  assert.equal(countSubstring('ababa', 'aba'), 1);
  assert.equal(countSubstring('aaaa', 'aa'), 2);
});

test('an empty sub counts 0, not one per position', () => {
  assert.equal(countSubstring('abc', ''), 0);
  assert.equal(countSubstring('', ''), 0);
});

test('countSubstring counts 0 for what is not there', () => {
  assert.equal(countSubstring('abc', 'd'), 0);
  assert.equal(countSubstring('ab', 'abc'), 0);
  assert.equal(countSubstring('', 'a'), 0);
});

test('countSubstring reads sub as a literal, never a pattern', () => {
  assert.equal(countSubstring('a.b.c', '.'), 2);
  assert.equal(countSubstring('x+y', '+'), 1);
});

// --- reverse ----------------------------------------------------------

test('reverse turns the string round', () => {
  assert.equal(reverse('abc'), 'cba');
  assert.equal(reverse(''), '');
  assert.equal(reverse('a'), 'a');
});

test('reverse keeps a non-BMP character whole', () => {
  assert.equal(reverse('a\u{1F600}b'), 'b\u{1F600}a');
  assert.equal(reverse('\u{1F600}'), '\u{1F600}');
  // What the split('') fold does to the same input, for contrast.
  assert.notEqual(
    'a\u{1F600}b'.split('').reverse().join(''),
    reverse('a\u{1F600}b'),
  );
});

test('reverse of reverse is the original', () => {
  for (const s of ['', 'a', 'hello', '\u{1F600}\u{1F601}!', 'ação']) {
    assert.equal(reverse(reverse(s)), s);
  }
});

// --- withCharAt -------------------------------------------------------

test('withCharAt replaces one position and returns a new string', () => {
  const s = 'hello';
  assert.equal(withCharAt(s, 0, 'H'), 'Hello');
  assert.equal(withCharAt(s, 4, '!'), 'hell!');
  assert.equal(s, 'hello', 'the original is never modified');
});

test('withCharAt indexes by code point', () => {
  assert.equal(withCharAt('\u{1F600}ab', 1, 'X'), '\u{1F600}Xb');
  assert.equal(withCharAt('\u{1F600}ab', 0, 'X'), 'Xab');
  // The slice sandwich, which indexes UTF-16 code units, gets this wrong.
  const s = '\u{1F600}ab';
  assert.notEqual(s.slice(0, 1) + 'X' + s.slice(2), withCharAt(s, 1, 'X'));
});

test('the replacement may itself be a non-BMP character', () => {
  assert.equal(withCharAt('abc', 1, '\u{1F600}'), 'a\u{1F600}c');
});

test('a negative index is an error, never counted from the end', () => {
  assert.throws(() => withCharAt('abc', -1, 'X'), RangeError);
  assert.throws(() => withCharAt('abc', 1.5, 'X'), RangeError);
});

test('an index past the end is an error', () => {
  assert.throws(() => withCharAt('abc', 3, 'X'), RangeError);
  assert.throws(() => withCharAt('', 0, 'X'), RangeError);
});

test('the replacement must be exactly one character', () => {
  assert.throws(() => withCharAt('abc', 0, ''), RangeError);
  assert.throws(() => withCharAt('abc', 0, 'XY'), RangeError);
});

// --- splitN -----------------------------------------------------------

test('splitN keeps the rest of the string in the last piece', () => {
  assert.deepEqual(splitN('a,b,c,d', ',', 2), ['a', 'b,c,d']);
  assert.deepEqual(splitN('a,b,c,d', ',', 3), ['a', 'b', 'c,d']);
  assert.deepEqual(splitN('a,b', ',', 1), ['a,b']);
});

test('splitN never pads, and keeps empty pieces', () => {
  assert.deepEqual(splitN('a,b', ',', 5), ['a', 'b']);
  assert.deepEqual(splitN('', ',', 3), ['']);
  assert.deepEqual(splitN('a,,b', ',', 5), ['a', '', 'b']);
});

test('splitN reads sep as literal text, of any length', () => {
  assert.deepEqual(splitN('k := v := w', ' := ', 2), ['k', 'v := w']);
  assert.deepEqual(splitN('a.b.c', '.', 2), ['a', 'b.c']);
});

test('splitN refuses an empty sep and an n below 1', () => {
  assert.throws(() => splitN('abc', '', 2), RangeError);
  assert.throws(() => splitN('abc', ',', 0), RangeError);
  assert.throws(() => splitN('abc', ',', 1.5), RangeError);
});

test('splitN agrees with split-and-join-the-tail', () => {
  for (let round = 0; round < 1000; round++) {
    const s = Array.from({ length: round % 12 }, () =>
      'ab,'.charAt(Math.floor(Math.random() * 3)),
    ).join('');
    const n = 1 + (round % 6);
    const parts = s.split(',');
    const expected =
      parts.length <= n
        ? parts
        : [...parts.slice(0, n - 1), parts.slice(n - 1).join(',')];
    assert.deepEqual(splitN(s, ',', n), expected, `s = ${s}, n = ${n}`);
  }
});
