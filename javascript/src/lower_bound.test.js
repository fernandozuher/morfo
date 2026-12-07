import test from 'node:test';
import assert from 'node:assert/strict';
import { lowerBound } from './lower_bound.js';

test('lowerBound finds the first position not before x', () => {
  const values = [1, 2, 2, 2, 5];
  assert.equal(lowerBound(values, 2), 1);
  assert.equal(lowerBound(values, 1), 0);
  assert.equal(lowerBound(values, 5), 4);
});

test('lowerBound answers the insertion point for an absent value', () => {
  const values = [1, 3, 5, 7];
  assert.equal(lowerBound(values, 0), 0);
  assert.equal(lowerBound(values, 4), 2);
  assert.equal(lowerBound(values, 8), 4);
});

test('lowerBound handles the boundaries', () => {
  assert.equal(lowerBound([], 3), 0);
  assert.equal(lowerBound([3], 3), 0);
  assert.equal(lowerBound([3], 4), 1);
});

test('lowerBound agrees with a linear scan on every position', () => {
  const values = [0, 0, 1, 1, 1, 4, 9, 9];
  for (let x = -1; x <= 10; x++) {
    const expected = values.findIndex((v) => !(v < x));
    assert.equal(
      lowerBound(values, x),
      expected === -1 ? values.length : expected,
    );
  }
});

test('lowerBound works on strings, the host order', () => {
  assert.equal(lowerBound(['ant', 'bee', 'cat'], 'bee'), 1);
});

test('lowerBound midpoint does not truncate to 32 bits', () => {
  // A virtual array longer than 2^31, all 0s then all 1s: with the
  // `(lo + hi) >> 1` midpoint the sum wraps negative and the search
  // never converges. ~32 probes, so nothing is allocated.
  const length = 4_000_000_000;
  const split = 3_000_000_000;
  const values = new Proxy(
    {},
    {
      get: (_target, key) =>
        key === 'length' ? length : Number(key) < split ? 0 : 1,
    },
  );
  assert.equal(lowerBound(values, 1), split);
});
