// shuffle, sample, choice and randomInt: the domain and the shape of each, the
// drawing itself through a Math.random the test controls, and uniformity by a
// chi-squared test on the real one, at a bar chance does not reach.
import test, { mock } from 'node:test';
import assert from 'node:assert/strict';
import { choice, randomInt, sample, shuffle } from '../src/index.ts';
import { assertUniform, chiSquared, tracked, untyped } from './support.ts';

const SAMPLES = 240_000;

function withRandom(values: any, body: any) {
  let at = 0;
  const random = mock.method(Math, 'random', () => {
    if (at >= values.length) assert.fail('drew more than was expected');
    return values[at++];
  });
  try {
    body();
    return at;
  } finally {
    random.mock.restore();
  }
}

const TOP = 1 - 2 ** -53;

// shuffle -----------------------------------------------------------------------

test('shuffle: in place, returning the same array', () => {
  const values = [1, 2, 3];
  assert.equal(shuffle(values), values);
  assert.deepEqual([...values].sort(), [1, 2, 3]);
});

test('shuffle: the empty and the one-element array, without drawing', () => {
  withRandom([], () => {
    assert.deepEqual(shuffle([]), []);
    assert.deepEqual(shuffle([1]), [1]);
  });
});

test('shuffle: back to front, each position drawing from the part not yet placed', () => {
  const low = [1, 2, 3, 4];
  assert.equal(
    withRandom([0, 0, 0], () => shuffle(low)),
    3,
  );
  assert.deepEqual(low, [2, 3, 4, 1]);
  const high = [1, 2, 3, 4];
  withRandom([TOP, TOP, TOP], () => shuffle(high));
  assert.deepEqual(high, [1, 2, 3, 4]);
});

test('shuffle: keeps every element, duplicates included', () => {
  const values = [1, 1, 2, 3];
  shuffle(values);
  assert.deepEqual([...values].sort(), [1, 1, 2, 3]);
  const big = Array.from({ length: 100_000 }, (_, i) => i);
  shuffle(big);
  assert.deepEqual(
    [...big].sort((a, b) => a - b),
    Array.from({ length: 100_000 }, (_, i) => i),
  );
});

test('shuffle: uniform over the 24 orders of four elements', () => {
  const tally = new Map();
  for (let round = 0; round < SAMPLES; round++) {
    const order = shuffle([0, 1, 2, 3]).join('');
    tally.set(order, (tally.get(order) ?? 0) + 1);
  }
  assert.equal(tally.size, 24);
  assertUniform([...tally.values()], 'shuffle');
});

test('the test can see a biased shuffle: drawing from the whole array', () => {
  const tally = new Map();
  for (let round = 0; round < 60_000; round++) {
    const values = [0, 1, 2, 3];
    for (let i = 0; i < 4; i++) {
      const j = Math.floor(Math.random() * 4);
      [values[i], values[j]] = [values[j], values[i]];
    }
    const order = values.join('');
    tally.set(order, (tally.get(order) ?? 0) + 1);
  }
  assert.throws(() => assertUniform([...tally.values()], 'naive'));
  assert.ok(chiSquared([...tally.values()]) > 1000);
});

// sample ------------------------------------------------------------------------

test('sample: k = 0 is empty, k = n is a permutation', () => {
  assert.deepEqual(sample([1, 2], 0), []);
  assert.deepEqual(sample([], 0), []);
  assert.deepEqual(sample([1, 2, 3], 3).sort(), [1, 2, 3]);
});

test('sample: k out of range or not an integer is a RangeError', () => {
  for (const k of [-1, 4, 1.5, NaN, Infinity]) {
    assert.throws(() => sample([1, 2, 3], k), RangeError, String(k));
  }
  assert.throws(() => sample([], 1), RangeError);
  assert.throws(() => untyped(sample)([1], '1'), RangeError);
  assert.throws(() => untyped(sample)([1]), RangeError);
});

test('sample: without replacement, by position', () => {
  for (let round = 0; round < 200; round++) {
    const drawn = sample([0, 1, 2, 3, 4, 5], 4);
    assert.equal(new Set(drawn).size, 4);
    for (const v of drawn) assert.ok(v >= 0 && v <= 5);
  }
  assert.deepEqual(sample([1, 1], 2), [1, 1]);
});

test('sample: the input is never read past k elements nor written', () => {
  const { values, tally } = tracked(Array.from({ length: 1000 }, (_, i) => i));
  const before = [...values];
  tally.reads = 0;
  sample(values, 10);
  assert.equal(tally.reads, 10);
  assert.equal(tally.writes, 0);
  assert.deepEqual([...values], before);
});

test('sample: a fresh array, even with k = n', () => {
  const values = [1, 2];
  const drawn = sample(values, 2);
  assert.notEqual(drawn, values);
});

test('sample: a falsy or undefined element comes back as it was', () => {
  const values = [0, undefined, null, ''];
  const drawn = sample(values, 4);
  assert.equal(drawn.length, 4);
  for (const v of values) assert.ok(drawn.includes(v));
});

test('sample: a draw order by the moved-index map, through a controlled generator', () => {
  let drawn: any[] = [];
  // i=0: j = 0 + floor(0.5 * 4) = 2, takes index 2; i=1: j = 1 + floor(0 * 3) = 1.
  withRandom([0.5, 0], () => {
    drawn = sample([10, 20, 30, 40], 2);
  });
  assert.deepEqual(drawn, [30, 20]);
  // Each j is 3, the last position, whatever stands there now: index 3, then
  // index 0 (swapped there by i=0), then 1 (by i=1), then 2 (by i=2).
  withRandom([TOP, TOP, TOP, TOP], () => {
    drawn = sample([10, 20, 30, 40], 4);
  });
  assert.deepEqual(drawn, [40, 10, 20, 30]);
});

test('sample: uniform over the ordered pairs of five elements', () => {
  const tally = new Map();
  for (let round = 0; round < SAMPLES; round++) {
    const [a, b] = sample([0, 1, 2, 3, 4], 2);
    const key = `${a}${b}`;
    tally.set(key, (tally.get(key) ?? 0) + 1);
  }
  assert.equal(tally.size, 20);
  assertUniform([...tally.values()], 'sample');
});

test('sample: drawing all of six is uniform over positions', () => {
  const tally = new Array(6).fill(0);
  for (let round = 0; round < SAMPLES; round++) {
    const drawn = sample([0, 1, 2, 3, 4, 5], 6);
    tally[drawn[2]]++;
  }
  assertUniform(tally, 'sample of all');
});

// choice ------------------------------------------------------------------------

test('choice: empty input is a RangeError', () => {
  assert.throws(() => choice([]), RangeError);
  assert.throws(() => untyped(choice)(''), RangeError);
});

test('choice: a single element is that element', () => {
  const only = {};
  assert.equal(choice([only]), only);
});

test('choice: reads exactly one element and writes nothing', () => {
  const { values, tally } = tracked([1, 2, 3]);
  choice(values);
  assert.equal(tally.reads, 1);
  assert.equal(tally.writes, 0);
});

test('choice: anything with a length and indexed elements', () => {
  assert.ok('abc'.includes(untyped(choice)('abc')));
  assert.ok([1, 2].includes(untyped(choice)(new Int8Array([1, 2]))));
});

test('choice: the first and the last position are reachable', () => {
  // Four divides 2^32, so the top draw is not rejected.
  withRandom([0], () => assert.equal(choice([1, 2, 3, 4]), 1));
  withRandom([TOP], () => assert.equal(choice([1, 2, 3, 4]), 4));
});

test('choice: uniform over the positions', () => {
  const tally = new Array(8).fill(0);
  const values = [0, 1, 2, 3, 4, 5, 6, 7];
  for (let round = 0; round < SAMPLES; round++) tally[choice(values)]++;
  assertUniform(tally, 'choice');
});

// randomInt ---------------------------------------------------------------------

test('randomInt: [0, n), n = 1 being always 0', () => {
  for (let round = 0; round < 1000; round++) {
    assert.equal(randomInt(1), 0);
    const v = randomInt(3);
    assert.ok(Number.isInteger(v) && v >= 0 && v < 3);
  }
});

test('randomInt: [lo, hi), negative bounds included', () => {
  for (let round = 0; round < 2000; round++) {
    const v = randomInt(-3, 2);
    assert.ok(Number.isInteger(v) && v >= -3 && v < 2);
  }
  assert.equal(randomInt(5, 6), 5);
  assert.equal(randomInt(-6, -5), -6);
});

test('randomInt: a second argument of undefined is the one-bound shape', () => {
  assert.equal(untyped(randomInt)(1, undefined), 0);
});

test('randomInt: n below 1, or not a safe integer, is a RangeError', () => {
  for (const n of [0, -1, 0.5, NaN, Infinity, -Infinity, 2 ** 53]) {
    assert.throws(() => randomInt(n), RangeError, String(n));
  }
  for (const n of ['5', null, 5n, true]) {
    assert.throws(() => untyped(randomInt)(n), RangeError, String(n));
  }
  assert.throws(() => untyped(randomInt)(), RangeError);
});

test('randomInt: lo >= hi, an unsafe bound or an unsafe range is a RangeError', () => {
  assert.throws(() => randomInt(1, 1), RangeError);
  assert.throws(() => randomInt(2, 1), RangeError);
  for (const bad of [0.5, NaN, Infinity, 2 ** 53]) {
    assert.throws(() => randomInt(bad, 2 ** 54), RangeError, String(bad));
    assert.throws(() => randomInt(0, bad), RangeError, String(bad));
  }
  assert.throws(() => untyped(randomInt)(0, '5'), RangeError);
  assert.throws(() => untyped(randomInt)(0, null), RangeError);
  const big = Number.MAX_SAFE_INTEGER;
  assert.throws(() => randomInt(-big, big), RangeError);
  assert.throws(() => randomInt(-1, big), RangeError);
});

test('randomInt: the widest legal ranges', () => {
  const big = Number.MAX_SAFE_INTEGER;
  for (let round = 0; round < 500; round++) {
    const whole = randomInt(big);
    assert.ok(Number.isSafeInteger(whole) && whole >= 0 && whole < big);
    const high = randomInt(1, big);
    assert.ok(Number.isSafeInteger(high) && high >= 1 && high < big);
    const low = randomInt(-big, 0);
    assert.ok(Number.isSafeInteger(low) && low >= -big && low < 0);
  }
});

test('randomInt: the two ends through a controlled generator', () => {
  withRandom([0], () => assert.equal(randomInt(7), 0));
  withRandom([0], () => assert.equal(randomInt(-3, 4), -3));
  // Eight divides 2^32, so no draw is rejected and the top maps to n - 1.
  withRandom([TOP], () => assert.equal(randomInt(8), 7));
  withRandom([TOP], () => assert.equal(randomInt(10, 18), 17));
});

test('randomInt: a draw at or above the largest multiple is rejected and drawn again', () => {
  // 2^32 % 3 is 1, so the single value 2^32 - 1 lies above the largest multiple.
  let answer = -1;
  const draws = withRandom([TOP, 0.5], () => {
    answer = randomInt(3);
  });
  assert.equal(draws, 2);
  // 0.5 * 2^32 is 2^31, and 2^31 % 3 is 2.
  assert.equal(answer, 2);
});

test('randomInt: past 2^32 it builds 53 bits from two draws', () => {
  let answer = -1;
  const draws = withRandom([0.5, 0.25], () => {
    answer = randomInt(2 ** 40);
  });
  assert.equal(draws, 2);
  // 2^31 * 2^21 + 2^19 is 2^52 + 2^19; only 2^19 is below 2^40.
  assert.equal(answer, 2 ** 19);
});

test('randomInt: exactly 2^32 still takes one draw', () => {
  let answer = -1;
  const draws = withRandom([0.75], () => {
    answer = randomInt(2 ** 32);
  });
  assert.equal(draws, 1);
  assert.equal(answer, 3 * 2 ** 30);
});

test('randomInt: uniform over a small range', () => {
  const tally = new Array(10).fill(0);
  for (let round = 0; round < SAMPLES; round++) tally[randomInt(10)]++;
  assertUniform(tally, 'randomInt(10)');
});

test('randomInt: uniform with two bounds', () => {
  const tally = new Array(7).fill(0);
  for (let round = 0; round < SAMPLES; round++) tally[randomInt(-3, 4) + 3]++;
  assertUniform(tally, 'randomInt(-3, 4)');
});

test('randomInt: where a plain modulo would favour the low half', () => {
  // 3 * 2^30 leaves 2^30 over in 2^32: under `% n` the first third is twice as likely.
  const tally = new Array(3).fill(0);
  for (let round = 0; round < SAMPLES; round++) {
    tally[Math.floor(randomInt(3 * 2 ** 30) / 2 ** 30)]++;
  }
  assertUniform(tally, 'randomInt(3 * 2^30)');
});

test('randomInt: uniform past 2^32', () => {
  const tally = new Array(16).fill(0);
  for (let round = 0; round < SAMPLES; round++) {
    tally[Math.floor(randomInt(2 ** 40) / 2 ** 36)]++;
  }
  assertUniform(tally, 'randomInt(2^40)');
});

test('randomInt: the low bits are uniform too, past 2^32', () => {
  const tally = new Array(8).fill(0);
  for (let round = 0; round < SAMPLES; round++) {
    tally[randomInt(2 ** 45) % 8]++;
  }
  assertUniform(tally, 'randomInt(2^45) low bits');
});
