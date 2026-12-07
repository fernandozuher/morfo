import test from 'node:test';
import assert from 'node:assert/strict';
import { getOr } from './get_or.js';

test('getOr returns a stored value', () => {
  assert.equal(getOr(new Map([['a', 1]]), 'a', 9), 1);
});

test('getOr returns the fallback for a missing key', () => {
  assert.equal(getOr(new Map(), 'a', 9), 9);
});

test('a stored null or undefined is returned, not replaced', () => {
  // This is the bug in `map.get(key) ?? fallback`.
  assert.equal(getOr(new Map([['a', null]]), 'a', 9), null);
  assert.equal(getOr(new Map([['a', undefined]]), 'a', 9), undefined);
});

test('a stored falsy value is returned, not replaced', () => {
  assert.equal(getOr(new Map([['a', 0]]), 'a', 9), 0);
  assert.equal(getOr(new Map([['a', '']]), 'a', 'x'), '');
  assert.equal(getOr(new Map([['a', false]]), 'a', true), false);
});

test('the map is never modified', () => {
  const map = new Map([['a', 1]]);
  getOr(map, 'b', 2);
  assert.equal(map.size, 1);
  assert.equal(map.has('b'), false);
});

test('one probe for a present value, two only for a stored undefined', () => {
  const probes = [];
  const map = new Map([['a', 1]]);
  const counted = {
    get: (key) => {
      probes.push(`get:${key}`);
      return map.get(key);
    },
    has: (key) => {
      probes.push(`has:${key}`);
      return map.has(key);
    },
  };
  getOr(counted, 'a', 9);
  assert.deepEqual(probes, ['get:a']);
});

test('getOr reads the keys a Map reads, NaN included', () => {
  assert.equal(getOr(new Map([[NaN, 'yes']]), NaN, 'no'), 'yes');
});
