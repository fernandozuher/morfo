// Hostile input, for JavaScript: keys that name the
// prototype, tokens that are very long or not text.
import test from 'node:test';
import assert from 'node:assert/strict';
import {
  chunkBy,
  count,
  counter,
  getOr,
  orIfFalsy,
  partition,
  uniqueBy,
  zipLongest,
} from '../src/index.ts';
import { assertNoPollution, output, untyped } from './support.ts';

const NAMES = [
  '__proto__',
  'constructor',
  'toString',
  'prototype',
  'hasOwnProperty',
];

test('counter: names of the prototype are ordinary keys', () => {
  const counts = counter([...NAMES, '__proto__', 'constructor']);
  assert.ok(counts instanceof Map);
  assert.equal(counts.size, NAMES.length);
  assert.equal(counts.get('__proto__'), 2);
  assert.equal(counts.get('constructor'), 2);
  assert.equal(counts.get('toString'), 1);
  assert.equal(Object.getPrototypeOf(counts), Map.prototype);
  assertNoPollution();
});

test('counter: a missing name is absent, not inherited', () => {
  const counts = counter(['a']);
  assert.equal(counts.get('__proto__'), undefined);
  assert.equal(counts.get('constructor'), undefined);
  assert.equal(counts.has('toString'), false);
});

test('counter: an object as a key does not touch its prototype', () => {
  const key = JSON.parse('{"__proto__": {"polluted": true}}');
  const counts = counter([key, key]);
  assert.equal(counts.get(key), 2);
  assertNoPollution();
});

test('getOr: names of the prototype are ordinary keys', () => {
  for (const name of NAMES) {
    assert.equal(getOr(new Map(), name, 'fallback'), 'fallback', name);
    assert.equal(getOr(new Map([[name, 1]]), name, 2), 1, name);
    assert.equal(
      getOr(new Map([[name, undefined]]), name, untyped(2)),
      undefined,
    );
  }
  assertNoPollution();
});

test('getOr: a stored object is handed back as it is', () => {
  const stored = JSON.parse('{"__proto__": {"polluted": true}}');
  assert.equal(
    getOr(new Map([['__proto__', stored]]), '__proto__', {}),
    stored,
  );
  assertNoPollution();
});

test('count: names of the prototype are ordinary values', () => {
  assert.equal(count(['__proto__', 'a'], '__proto__'), 1);
  assert.equal(count(['constructor'], 'toString'), 0);
  assertNoPollution();
});

test('uniqueBy, partition, chunkBy and zipLongest: such values pass as any other', () => {
  const key = (v: any) => v;
  assert.deepEqual(uniqueBy(['__proto__', '__proto__', 'a'], key), [
    '__proto__',
    'a',
  ]);
  assert.deepEqual(
    partition(['__proto__', 'a'], (v) => v === 'a'),
    [['a'], ['__proto__']],
  );
  assert.deepEqual(
    [...chunkBy(['__proto__', '__proto__'], (a, b) => a === b)],
    [['__proto__', '__proto__']],
  );
  assert.deepEqual(zipLongest(['__proto__'], [], 'constructor'), [
    ['__proto__', 'constructor'],
  ]);
  assertNoPollution();
});

test('orIfFalsy: an own __proto__ key makes a populated object, no prototype is touched', () => {
  const own = JSON.parse('{"__proto__": {"polluted": true}}');
  assert.equal(orIfFalsy(own, 'fallback'), own);
  assert.equal(orIfFalsy({ __proto__: null }, 'fallback'), 'fallback');
  assertNoPollution();
});

test('tokens that name the prototype, through real input', () => {
  assert.equal(
    output(
      `const counts = counter(readLn(String));
       console.log(counts.get('__proto__'), counts.get('constructor'), counts.get('toString'));
       console.log(Object.keys(Object.prototype).length, ({}).polluted);`,
      '__proto__ constructor __proto__ toString\n',
    ),
    '2 1 1\n0 undefined\n',
  );
});

test('a token is read in one piece at any length', () => {
  const token = 'x'.repeat(3_000_000);
  assert.equal(
    output(
      'const t = read(String); console.log(t.length, t === "x".repeat(3000000));',
      `${token}\n`,
    ),
    '3000000 true\n',
  );
});

test('a token straddling the 64 KiB read buffer is not split', () => {
  const left = 'a'.repeat(65_530);
  const right = 'b'.repeat(100);
  assert.equal(
    output(
      'const [a, b] = read(String, String); console.log(a.length, b);',
      `${left} ${right}\n`,
    ),
    `65530 ${right}\n`,
  );
  const one = 'c'.repeat(65_536);
  assert.equal(
    output(
      'const a = read(String); const b = read(String); console.log(a.length, b);',
      `${one} d`,
    ),
    '65536 d\n',
  );
});

test('a multi-byte character straddling the read buffer decodes whole', () => {
  // 65535 bytes of ASCII put the first byte of the two-byte character at the very end.
  const token = `${'a'.repeat(65_535)}é${'b'.repeat(10)}`;
  assert.equal(
    output(
      'const t = read(String); console.log(t.length, t.at(65535));',
      `${token}\n`,
    ),
    '65546 é\n',
  );
});

test('a line of a million tokens, and one of several chunks', () => {
  const tokens = new Array(1_000_000).fill('7');
  assert.equal(
    output(
      'const a = readLn(Number); console.log(a.length, a[999999]);',
      `${tokens.join(' ')}\n`,
    ),
    '1000000 7\n',
  );
});

test('a very long run of digits is Infinity under Number, not a crash', () => {
  assert.equal(
    output('console.log(read(Number))', `${'9'.repeat(1_000_000)}\n`),
    'Infinity\n',
  );
});

test('NUL bytes and invalid UTF-8 are data, the replacement character standing in', () => {
  assert.equal(
    output(
      'const t = read(String); console.log(t.length, t.codePointAt(1));',
      'a\0b\n',
    ),
    '3 0\n',
  );
  assert.equal(
    output(
      'const t = read(String); console.log([...t].map((c) => c.codePointAt(0)).join(" "));',
      Buffer.from([0x61, 0xff, 0x62, 0x0a]),
    ),
    '97 65533 98\n',
  );
});
