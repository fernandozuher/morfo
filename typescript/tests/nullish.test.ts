// nullish.md: the whole falsy set, the types the table cannot name, and the two
// no-argument answers.
import test from 'node:test';
import assert from 'node:assert/strict';
import { orIfFalsy, orIfNullish } from '../src/index.ts';

class Basket {
  items: number[];

  constructor() {
    this.items = [];
  }
}

const FALLBACK = { fallback: true };

const FALSY = {
  null: null,
  undefined,
  false: false,
  zero: 0,
  'negative zero': -0,
  'decimal zero': 0.0,
  'bigint zero': 0n,
  'empty string': '',
  'empty array': [],
  'empty plain object': {},
  'object with no prototype': Object.create(null),
  'empty Map': new Map(),
  'empty Set': new Set(),
  'empty Map subclass': new (class extends Map {})(),
  'empty Array subclass': new (class extends Array {})(),
};

const TRUTHY = {
  true: true,
  one: 1,
  minus: -1,
  fraction: 0.5,
  NaN: NaN,
  Infinity: Infinity,
  'bigint one': 1n,
  'a space': ' ',
  'the text 0': '0',
  'the text false': 'false',
  'populated array': [0],
  'array holding undefined': [undefined],
  'populated object': { a: undefined },
  'populated Map': new Map([[0, 0]]),
  'populated Set': new Set([0]),
  'populated object with no prototype': Object.assign(Object.create(null), {
    a: 1,
  }),
  Date: new Date(0),
  'invalid Date': new Date(NaN),
  RegExp: /x/,
  'class instance': new Basket(),
  'empty-looking class instance': new (class {})(),
  function: () => 0,
  Symbol: Symbol('s'),
  'boxed false': new Boolean(false),
  'boxed zero': new Number(0),
  'boxed empty string': new String(''),
  Promise: Promise.resolve(),
  WeakMap: new WeakMap(),
  Error: new Error('x'),
};

for (const [name, value] of Object.entries(FALSY)) {
  test(`orIfFalsy: ${name} is falsy`, () => {
    assert.equal(orIfFalsy(value, FALLBACK), FALLBACK);
    assert.ok(Object.is(orIfFalsy(FALLBACK, value), FALLBACK));
    assert.ok(Object.is(orIfFalsy(value), value), 'the last one comes back');
  });
}

for (const [name, value] of Object.entries(TRUTHY)) {
  test(`orIfFalsy: ${name} is truthy`, () => {
    assert.ok(Object.is(orIfFalsy(value, FALLBACK), value));
  });
}

test('orIfFalsy: the first that passes wins, later ones are not looked at', () => {
  assert.equal(orIfFalsy(0, '', 3, 4), 3);
});

test('orIfFalsy: when every one is falsy the last comes back, not null', () => {
  const last: any[] = [];
  assert.equal(orIfFalsy(0, last), last);
  assert.equal(orIfFalsy(null, ''), '');
  assert.ok(Object.is(orIfFalsy(0, -0), -0));
  assert.equal(orIfFalsy(undefined, 0), 0);
  assert.equal(orIfFalsy(0, undefined), undefined);
});

test('orIfFalsy: with no arguments, the empty answer and no throw', () => {
  assert.equal(orIfFalsy(), undefined);
});

test('orIfFalsy: mixed types through one call', () => {
  assert.equal(orIfFalsy(0, 'Bon Appetit'), 'Bon Appetit');
  assert.deepEqual(orIfFalsy('', 0, [1]), [1]);
});

test('orIfFalsy: returns the argument itself, never a copy', () => {
  const populated = [1];
  assert.equal(orIfFalsy(populated, 2), populated);
});

for (const [name, value] of Object.entries({
  zero: 0,
  'negative zero': -0,
  false: false,
  'empty string': '',
  'empty array': [],
  'empty Map': new Map(),
  NaN: NaN,
  'bigint zero': 0n,
})) {
  test(`orIfNullish: ${name} is a value, not an absence`, () => {
    assert.ok(Object.is(orIfNullish(value, FALLBACK), value));
    assert.ok(Object.is(orIfNullish(null, value, FALLBACK), value));
    assert.ok(Object.is(orIfNullish(undefined, value, FALLBACK), value));
  });
}

test('orIfNullish: null and undefined both trigger the fallback', () => {
  assert.equal(orIfNullish(null, 1), 1);
  assert.equal(orIfNullish(undefined, 1), 1);
  assert.equal(orIfNullish(null, undefined, 1), 1);
});

test('orIfNullish: when every one is nullish the last comes back', () => {
  assert.equal(orIfNullish(null, undefined), undefined);
  assert.equal(orIfNullish(undefined, null), null);
  assert.equal(orIfNullish(null), null);
  assert.equal(orIfNullish(undefined), undefined);
});

test('orIfNullish: with no arguments, the empty answer and no throw', () => {
  assert.equal(orIfNullish(), undefined);
});

test('orIfNullish: mixed types through one call, and the argument itself', () => {
  const object = {};
  assert.equal(orIfNullish(null, object, 3), object);
  assert.equal(orIfNullish(null, '', 3), '');
});

test('the two differ on exactly the falsy non-nullish values', () => {
  for (const value of [0, '', false, []]) {
    assert.equal(orIfFalsy(value, FALLBACK), FALLBACK);
    assert.notEqual(orIfNullish(value, FALLBACK), FALLBACK);
  }
});
