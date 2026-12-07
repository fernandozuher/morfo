import test from 'node:test';
import assert from 'node:assert/strict';
import { splitN } from './split_n.js';

test('splitN keeps the rest of the string in the last piece', () => {
  assert.deepEqual(splitN('a,b,c,d', ',', 2), ['a', 'b,c,d']);
  assert.deepEqual(splitN('a,b,c,d', ',', 3), ['a', 'b', 'c,d']);
});

test('n of 1 gives the whole string as one piece', () => {
  assert.deepEqual(splitN('a,b', ',', 1), ['a,b']);
});

test('fewer separators than n - 1 give as many pieces as there are', () => {
  assert.deepEqual(splitN('a,b', ',', 5), ['a', 'b']);
  assert.deepEqual(splitN('ab', ',', 3), ['ab']);
  assert.deepEqual(splitN('', ',', 3), ['']);
});

test('empty pieces are kept', () => {
  assert.deepEqual(splitN('a,,b', ',', 5), ['a', '', 'b']);
  assert.deepEqual(splitN(',a,', ',', 5), ['', 'a', '']);
});

test('sep may be several characters, and is literal, never a pattern', () => {
  assert.deepEqual(splitN('k := v := w', ' := ', 2), ['k', 'v := w']);
  assert.deepEqual(splitN('a.b.c', '.', 2), ['a', 'b.c']);
});

test('an empty sep or an n below 1 is a RangeError', () => {
  assert.throws(() => splitN('abc', '', 2), RangeError);
  assert.throws(() => splitN('abc', ',', 0), RangeError);
  assert.throws(() => splitN('abc', ',', 1.5), RangeError);
});

test('splitN agrees with split-and-join-the-tail over random strings', () => {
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
