// strings.md, what the shared table cannot reach: code units and code points, the
// kind of each error, literal separators, and long strings.
import test from 'node:test';
import assert from 'node:assert/strict';
import { countSubstring, reverse, splitN, withCharAt } from '../src/index.ts';
import { untyped } from './support.ts';

const EMOJI = '\u{1F600}';

test('countSubstring: empty sub is 0, whatever s is', () => {
  assert.equal(countSubstring('abc', ''), 0);
  assert.equal(countSubstring('', ''), 0);
});

test('countSubstring: a sub longer than s is 0, and no occurrence is 0', () => {
  assert.equal(countSubstring('a', 'ab'), 0);
  assert.equal(countSubstring('', 'a'), 0);
  assert.equal(countSubstring('abc', 'x'), 0);
});

test('countSubstring: never overlapping, the scan resuming past each match', () => {
  assert.equal(countSubstring('aaa', 'aa'), 1);
  assert.equal(countSubstring('aaaa', 'aa'), 2);
  assert.equal(countSubstring('abab', 'ab'), 2);
  assert.equal(countSubstring('abcabc', 'ca'), 1);
});

test('countSubstring: the text is literal, never a pattern', () => {
  assert.equal(countSubstring('a.b.c', '.'), 2);
  assert.equal(countSubstring('a(b', '('), 1);
  assert.equal(countSubstring('abc', '.'), 0);
  assert.equal(countSubstring('a|b', '|'), 1);
});

test('countSubstring: UTF-16 code units, the host string element', () => {
  assert.equal(countSubstring(EMOJI + EMOJI, EMOJI), 2);
  assert.equal(countSubstring(EMOJI, '\uD83D'), 1);
  assert.equal(countSubstring('é', 'é'), 0);
});

test('countSubstring: a million characters', () => {
  assert.equal(countSubstring('a'.repeat(1_000_000), 'a'), 1_000_000);
  assert.equal(countSubstring('ab'.repeat(500_000), 'ba'), 499_999);
});

test('reverse: the empty string and an ASCII word', () => {
  assert.equal(reverse(''), '');
  assert.equal(reverse('a'), 'a');
  assert.equal(reverse('abc'), 'cba');
});

test('reverse: code points, so a surrogate pair stays whole', () => {
  assert.equal(reverse(`a${EMOJI}b`), `b${EMOJI}a`);
  assert.equal(reverse(EMOJI + '\u{1F601}'), '\u{1F601}' + EMOJI);
});

test('reverse: a combining mark reverses away from its letter, as the doc warns', () => {
  assert.equal(reverse('éx'), 'x́e');
});

test('reverse: a lone surrogate is one unit and survives', () => {
  assert.equal(reverse('a\uD83Db'), 'b\uD83Da');
});

test('reverse: twice is the original, on a long string', () => {
  const s = `ab${EMOJI}`.repeat(200_000);
  assert.equal(reverse(reverse(s)), s);
  assert.equal(reverse(s).slice(0, 4), `${EMOJI}ba`);
});

test('withCharAt: a new string with one position replaced', () => {
  assert.equal(withCharAt('abc', 1, 'X'), 'aXc');
  assert.equal(withCharAt('abc', 0, 'X'), 'Xbc');
  assert.equal(withCharAt('abc', 2, 'X'), 'abX');
});

test('withCharAt: the index counts code points, and c may be one', () => {
  assert.equal(withCharAt(`${EMOJI}bc`, 1, 'X'), `${EMOJI}Xc`);
  assert.equal(withCharAt(`${EMOJI}bc`, 0, 'X'), 'Xbc');
  assert.equal(withCharAt('abc', 1, EMOJI), `a${EMOJI}c`);
  assert.equal(withCharAt('a', 0, '\uD83D'), '\uD83D');
});

test('withCharAt: a negative, past-the-end or fractional index is a RangeError', () => {
  for (const i of [-1, 3, 1.5, NaN, Infinity, -Infinity]) {
    assert.throws(() => withCharAt('abc', i, 'X'), RangeError, String(i));
  }
  assert.throws(() => withCharAt('', 0, 'X'), RangeError);
  assert.throws(() => withCharAt(`${EMOJI}b`, 2, 'X'), RangeError);
  assert.throws(() => untyped(withCharAt)('abc', '1', 'X'), RangeError);
});

test('withCharAt: c must be exactly one character', () => {
  assert.throws(() => withCharAt('abc', 0, ''), RangeError);
  assert.throws(() => withCharAt('abc', 0, 'XY'), RangeError);
  assert.throws(() => withCharAt('abc', 0, `${EMOJI}${EMOJI}`), RangeError);
  assert.throws(() => withCharAt('abc', 0, 'é'), RangeError);
});

test('withCharAt: the original is untouched', () => {
  const s = 'abc';
  withCharAt(s, 0, 'X');
  assert.equal(s, 'abc');
});

test('splitN: at most n pieces, the last one holding the rest', () => {
  assert.deepEqual(splitN('a,b,c,d', ',', 2), ['a', 'b,c,d']);
  assert.deepEqual(splitN('a,b,c,d', ',', 3), ['a', 'b', 'c,d']);
  assert.deepEqual(splitN('a,b', ',', 1), ['a,b']);
});

test('splitN: fewer separators than n - 1 are not padded', () => {
  assert.deepEqual(splitN('a,b', ',', 5), ['a', 'b']);
  assert.deepEqual(splitN('ab', ',', 5), ['ab']);
  assert.deepEqual(splitN('a,b', ',', 2 ** 53), ['a', 'b']);
});

test('splitN: empty pieces are kept', () => {
  assert.deepEqual(splitN('a,,b', ',', 5), ['a', '', 'b']);
  assert.deepEqual(splitN(',a', ',', 5), ['', 'a']);
  assert.deepEqual(splitN('a,', ',', 5), ['a', '']);
  assert.deepEqual(splitN('', ',', 5), ['']);
  assert.deepEqual(splitN(',', ',', 1), [',']);
  assert.deepEqual(splitN(',', ',', 2), ['', '']);
});

test('splitN: the separator is literal text, and may be longer than one', () => {
  assert.deepEqual(splitN('a.b', '.', 2), ['a', 'b']);
  assert.deepEqual(splitN('a||b', '||', 2), ['a', 'b']);
  assert.deepEqual(splitN('a+b', '+', 5), ['a', 'b']);
  assert.deepEqual(splitN('aaa', 'aa', 3), ['', 'a']);
});

test('splitN: n below 1, a fraction and an empty separator are RangeErrors', () => {
  for (const n of [0, -1, 1.5, NaN, Infinity]) {
    assert.throws(() => splitN('a', ',', n), RangeError, String(n));
  }
  assert.throws(() => untyped(splitN)('a', ','), RangeError);
  assert.throws(() => splitN('a', '', 2), RangeError);
  assert.throws(() => splitN('', '', 1), RangeError);
});

test('splitN: agrees with split-and-rejoin over seeded strings', () => {
  const letters = 'a,b';
  for (let seed = 0; seed < 3 ** 7; seed++) {
    let s = '';
    for (let v = seed, i = 0; i < 7; i++, v = Math.floor(v / 3)) {
      s += letters[v % 3];
    }
    for (let n = 1; n <= 9; n++) {
      const all = s.split(',');
      const expected =
        all.length <= n
          ? all
          : [...all.slice(0, n - 1), all.slice(n - 1).join(',')];
      assert.deepEqual(splitN(s, ',', n), expected, `${s} ${n}`);
    }
  }
});

test('splitN: a long string with many pieces', () => {
  const s = 'x,'.repeat(500_000);
  const pieces = splitN(s, ',', 1_000_001);
  assert.equal(pieces.length, 500_001);
  assert.equal(pieces[pieces.length - 1], '');
});
