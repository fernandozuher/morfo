// The public surface held against the tests: the module exports what the docs
// list, and every export is called from a test written for it.
import test from 'node:test';
import assert from 'node:assert/strict';
import { readdirSync, readFileSync } from 'node:fs';
import * as morfo from '../src/index.ts';
import { EXPORTS } from './support.ts';

const HERE = new URL('.', import.meta.url);

test('index exports exactly the list of the docs', () => {
  assert.deepEqual(Object.keys(morfo).sort(), [...EXPORTS].sort());
});

test('every export is a function', () => {
  for (const name of EXPORTS) {
    assert.equal(
      typeof (morfo as Record<string, unknown>)[name],
      'function',
      name,
    );
  }
});

test('every export is called by a test of its own in this folder', () => {
  const sources = readdirSync(HERE)
    .filter(
      (f) =>
        /\.test\./.test(f) &&
        !f.startsWith('shared_') &&
        !f.startsWith('surface'),
    )
    .map((f) => readFileSync(new URL(f, HERE), 'utf8'))
    .join('\n');
  for (const name of EXPORTS) {
    assert.match(sources, new RegExp(`\\b${name}\\(`), name);
  }
});
