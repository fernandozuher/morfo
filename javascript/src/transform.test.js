import test from 'node:test';
import assert from 'node:assert/strict';
import { transform } from './transform.js';

test('transform rewrites every element in place', () => {
  const values = [1, 2, 3];
  transform(values, (v) => v * 2);
  assert.deepEqual(values, [2, 4, 6]);
});

test('transform returns the very array it was given', () => {
  const values = [1];
  assert.equal(
    transform(values, (v) => v),
    values,
  );
});

test('transform runs front to back', () => {
  const seen = [];
  transform([1, 2, 3], (v) => {
    seen.push(v);
    return v;
  });
  assert.deepEqual(seen, [1, 2, 3]);
});

test('a function reading the array sees what it has already written', () => {
  // A prefix sum: each call reads the element before it, already
  // rewritten, which is what front-to-back order buys.
  const values = [1, 2, 3, 4];
  let i = 0;
  transform(values, (v) => {
    const running = v + (i === 0 ? 0 : values[i - 1]);
    i++;
    return running;
  });
  assert.deepEqual(values, [1, 3, 6, 10]);
});

test('empty input comes back unchanged', () => {
  assert.deepEqual(
    transform([], (v) => v * 2),
    [],
  );
});

test('transform calls f exactly once per element', () => {
  let calls = 0;
  transform([1, 2, 3, 4], (v) => {
    calls++;
    return v;
  });
  assert.equal(calls, 4);
});
