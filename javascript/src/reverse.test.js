import test from 'node:test';
import assert from 'node:assert/strict';
import { reverse } from './reverse.js';

test('reverse turns a string around', () => {
  assert.equal(reverse('abc'), 'cba');
  assert.equal(reverse('a'), 'a');
  assert.equal(reverse(''), '');
});

test('reverse walks code points, not UTF-16 code units', () => {
  // `s.split('').reverse().join('')` tears the surrogate pair here and
  // gives back two replacement characters.
  const reversed = reverse('ab\u{1F600}');
  assert.equal(reversed, '\u{1F600}ba');
  assert.equal([...reversed][0], '\u{1F600}');
});

test('every non-BMP character survives the round trip', () => {
  const s = '\u{1F600}\u{1F1E7}x\u{10437}';
  assert.equal(reverse(reverse(s)), s);
  assert.equal(reverse(s).includes('�'), false);
});

test('reverse does not modify its argument, strings being immutable', () => {
  const s = 'abc';
  reverse(s);
  assert.equal(s, 'abc');
});
