// math.md, what the shared table cannot reach: floats summed exactly, sizes past
// the argument-list limit, both numeric types of modPow, and every domain error.
import test from 'node:test';
import assert from 'node:assert/strict';
import {
  bitWidth,
  gcd,
  idiv,
  lcm,
  max,
  maxBy,
  min,
  minBy,
  minMax,
  modPow,
  popcount,
  sum,
  trailingZeros,
} from '../src/index.ts';
import { once, seeded, Source, tracked, untyped } from './support.ts';

// A double as an integer count of 2^-1074, so that sums of them are exact.
function scaled(x: any) {
  const view = new DataView(new ArrayBuffer(8));
  view.setFloat64(0, x);
  const bits = view.getBigUint64(0);
  const negative = bits >> 63n === 1n;
  const exponent = (bits >> 52n) & 0x7ffn;
  const fraction = bits & ((1n << 52n) - 1n);
  const magnitude =
    exponent === 0n ? fraction : (fraction | (1n << 52n)) << (exponent - 1n);
  return negative ? -magnitude : magnitude;
}

// The double nearest an integer count of 2^-1074, ties to even.
function unscaled(total: any) {
  if (total === 0n) return 0;
  const negative = total < 0n;
  let magnitude = negative ? -total : total;
  const length = magnitude.toString(2).length;
  let shift = 0;
  if (length > 53) {
    shift = length - 53;
    const remainder = magnitude & ((1n << BigInt(shift)) - 1n);
    const half = 1n << BigInt(shift - 1);
    magnitude >>= BigInt(shift);
    if (remainder > half || (remainder === half && magnitude & 1n)) {
      magnitude += 1n;
    }
  }
  const answer = Number(magnitude) * 2 ** (shift - 1074);
  return negative ? -answer : answer;
}

const exactSum = (values: any) =>
  unscaled(values.reduce((t: any, v: any) => t + scaled(v), 0n));

// sum ---------------------------------------------------------------------------

test('sum: empty input is 0', () => {
  assert.equal(sum([]), 0);
  assert.equal(sum(once([])), 0);
});

test('sum: every iterable shape', () => {
  assert.equal(sum([1, 2, 3]), 6);
  assert.equal(sum(once([1, 2, 3])), 6);
  assert.equal(sum(new Set([1, 2, 2])), 3);
  assert.equal(sum(new Map([[0, 4]]).values()), 4);
  assert.equal(sum(new Float64Array([0.5, 0.25])), 0.75);
});

test('sum: a generator is read once', () => {
  const source = new Source([1, 2.5]);
  assert.equal(sum(source), 3.5);
  assert.equal(source.iterators, 1);
  assert.equal(source.nexts, 3);
});

test('sum: fractions are summed exactly and rounded once', () => {
  assert.equal(sum([0.1, 0.2, 0.3]), 0.6);
  assert.equal(sum([1e100, 1, -1e100]), 1);
  assert.equal(sum([1, 1e100, 1, -1e100]), 2);
  assert.equal(sum([0.1, -0.1]), 0);
  assert.equal(sum(new Array(10).fill(0.1)), 1);
});

test('sum: the last rounding breaks a tie by what lies below it', () => {
  assert.equal(sum([1, 2 ** -53]), 1);
  assert.equal(sum([1, 2 ** -53, 2 ** -105]), 1 + 2 ** -52);
  assert.equal(sum([1 + 2 ** -52, 2 ** -53]), 1 + 2 ** -51);
  assert.equal(sum([-1, -(2 ** -53), -(2 ** -105)]), -1 - 2 ** -52);
});

test('sum: agrees with exact big-integer arithmetic on seeded random doubles', () => {
  for (let seed = 1; seed <= 300; seed++) {
    const next = seeded(seed);
    const length = 1 + Math.floor(next() * 40);
    const values = Array.from({ length }, () => {
      const magnitude = (next() * 2 - 1) * 2 ** Math.floor(next() * 120 - 60);
      return next() < 0.15 ? Math.round(magnitude) : magnitude;
    });
    assert.equal(sum(values), exactSum(values), `seed ${seed}`);
  }
});

test('sum: cancelling values of mixed sizes stay exact', () => {
  for (let seed = 1; seed <= 100; seed++) {
    const next = seeded(seed);
    const values = [];
    for (let i = 0; i < 12; i++) {
      const v = (next() - 0.5) * 2 ** Math.floor(next() * 200 - 100);
      values.push(v, -v, next() * 1e-20);
    }
    assert.equal(sum(values), exactSum(values), `seed ${seed}`);
  }
});

test('sum: safe whole numbers add exactly, and past the safe range too', () => {
  const big = Number.MAX_SAFE_INTEGER;
  assert.equal(sum([big, 0]), big);
  assert.equal(sum([big - 1, 1]), big);
  assert.equal(sum([big, -big]), 0);
  assert.equal(sum([big, big]), 2 * big);
  assert.equal(sum([2 ** 53, 1, 1]), 2 ** 53 + 2);
  assert.equal(sum([1, 1, 2 ** 53]), 2 ** 53 + 2);
  assert.equal(sum([big, 1, 1, -big]), 2);
});

test('sum: nothing but negative zeros is a negative zero', () => {
  assert.ok(Object.is(sum([-0]), -0));
  assert.ok(Object.is(sum([-0, -0, -0]), -0));
  assert.ok(Object.is(sum([-0, 0]), 0));
  assert.ok(Object.is(sum([0, -0]), 0));
  assert.ok(Object.is(sum([]), 0));
  assert.ok(Object.is(sum([-0, 5]), 5));
  assert.ok(Object.is(sum([-0, 0.5, -0.5]), 0));
  assert.ok(Object.is(sum([-0, 1e300, -1e300]), 0));
});

test('sum: an infinity or a NaN gives what a plain loop gives', () => {
  for (const values of [
    [Infinity, 1],
    [1, Infinity],
    [-Infinity, 1.5],
    [Infinity, -Infinity],
    [NaN, 1],
    [1.5, NaN],
    [Infinity, NaN],
  ]) {
    const plain = values.reduce((a, b) => a + b, 0);
    assert.ok(Object.is(sum(values), plain), String(values));
  }
});

test('sum: a total past the range is an infinity, even if later values bring it back', () => {
  const m = Number.MAX_VALUE;
  assert.equal(sum([m, m]), Infinity);
  assert.equal(sum([-m, -m]), -Infinity);
  assert.equal(sum([m, m, -m]), Infinity);
  assert.equal(sum([m, 1]), m);
});

test('sum: leaves the input alone', () => {
  const values = Object.freeze([0.1, 0.2]);
  sum(values);
  assert.deepEqual([...values], [0.1, 0.2]);
});

// max, min ----------------------------------------------------------------------

test('max and min: every iterable shape', () => {
  const values = [3, 1, 2];
  for (const f of [max, min]) {
    const expected = f === max ? 3 : 1;
    assert.equal(f(values), expected);
    assert.equal(f(once(values)), expected);
    assert.equal(f(new Set(values)), expected);
    assert.equal(f(new Map(values.entries()).values()), expected);
    assert.equal(f(new Int16Array(values)), expected);
  }
});

test('max and min: empty input is a RangeError, not a sentinel', () => {
  assert.throws(() => max([]), RangeError);
  assert.throws(() => min([]), RangeError);
  assert.throws(() => max(once([])), RangeError);
  assert.throws(() => min(new Set()), RangeError);
});

test('max and min: past the size that overflows an argument list', () => {
  for (const n of [200_000, 3_000_000]) {
    const values = Array.from({ length: n }, (_, i) => (i * 7) % n);
    assert.equal(max(values), n - 1);
    assert.equal(min(values), 0);
  }
});

test('max and min: the infinities are ordinary values', () => {
  assert.equal(max([-Infinity, Infinity, 0]), Infinity);
  assert.equal(min([-Infinity, Infinity, 0]), -Infinity);
  assert.equal(max([-Infinity]), -Infinity);
  assert.equal(min([Infinity]), Infinity);
});

test('max and min: read once and neither copy nor write the array', () => {
  const source = new Source([1, 2]);
  max(source);
  assert.equal(source.iterators, 1);
  const { values, tally } = tracked([3, 1, 2]);
  max(values);
  min(values);
  assert.equal(tally.writes, 0);
  assert.deepEqual([...values], [3, 1, 2]);
});

// maxBy, minBy ------------------------------------------------------------------

test('maxBy and minBy: every iterable shape', () => {
  const length = (s: any) => s.length;
  const words = ['a', 'ccc', 'bb'];
  assert.equal(maxBy(once(words), length), 'ccc');
  assert.equal(minBy(once(words), length), 'a');
  assert.equal(maxBy(new Set(words), length), 'ccc');
  assert.equal(minBy(new Map(words.entries()).values(), length), 'a');
});

test('maxBy and minBy: the first of equal keys, for both', () => {
  const a = { k: 1 };
  const b = { k: 1 };
  assert.equal(
    maxBy([a, b], (o) => o.k),
    a,
  );
  assert.equal(
    minBy([a, b], (o) => o.k),
    a,
  );
});

test('maxBy and minBy: keys of any type compared with its own > and <', () => {
  const words = ['b', 'c', 'a'];
  assert.equal(
    maxBy(words, (s) => s),
    'c',
  );
  assert.equal(
    minBy(words, (s) => s),
    'a',
  );
  assert.equal(
    maxBy([1, 2], (v) => BigInt(-v)),
    1,
  );
  assert.equal(
    minBy([1, 2], (v) => BigInt(-v)),
    2,
  );
});

test('maxBy and minBy: the key once per element, passing the value alone', () => {
  for (const f of [maxBy, minBy]) {
    const calls: any[] = [];
    f([5, 6], (...args) => {
      calls.push(args);
      return args[0];
    });
    assert.deepEqual(calls, [[5], [6]]);
  }
});

test('maxBy and minBy: an empty iterable is a RangeError and the key is not called', () => {
  for (const f of [maxBy, minBy]) {
    assert.throws(
      () =>
        f(once([]), () => {
          assert.fail('no element to take the key of');
        }),
      RangeError,
    );
  }
});

test('maxBy and minBy: a key of NaN never displaces the running best', () => {
  assert.equal(
    maxBy([1, 2], (v) => (v === 2 ? NaN : v)),
    1,
  );
  assert.equal(
    minBy([1, 2], (v) => (v === 2 ? NaN : v)),
    1,
  );
});

test('maxBy and minBy: past the size that overflows an argument list', () => {
  const values = Array.from({ length: 500_000 }, (_, i) => i);
  assert.equal(
    maxBy(values, (v) => v),
    499_999,
  );
  assert.equal(
    minBy(values, (v) => v),
    0,
  );
});

// minMax ------------------------------------------------------------------------

test('minMax: every iterable shape, and a generator once', () => {
  const values = [2, 3, 1];
  assert.deepEqual(minMax(values), [1, 3]);
  assert.deepEqual(minMax(once(values)), [1, 3]);
  assert.deepEqual(minMax(new Set(values)), [1, 3]);
  assert.deepEqual(minMax(new Map(values.entries()).values()), [1, 3]);
  const source = new Source(values);
  minMax(source);
  assert.equal(source.iterators, 1);
  assert.equal(source.nexts, 4);
});

test('minMax: a single element is both, and the result is a fresh pair', () => {
  assert.deepEqual(minMax([1]), [1, 1]);
  assert.notEqual(minMax([1]), minMax([1]));
});

test('minMax: the first of the equal smallest and the first of the equal largest', () => {
  const wrap = (v: any) => ({ valueOf: () => v });
  const a = wrap(1);
  const b = wrap(1);
  const c = wrap(2);
  const d = wrap(2);
  const [lo, hi] = minMax([c, a, d, b]);
  assert.equal(lo, a);
  assert.equal(hi, c);
});

test('minMax: empty input is a RangeError', () => {
  assert.throws(() => minMax([]), RangeError);
  assert.throws(() => minMax(once([])), RangeError);
});

// Math.min and Math.max answer NaN for a NaN anywhere, and so do min() and
// max() here. Left to `<` alone minMax() kept a NaN only where it came first:
// [1, NaN, 2] was [1, 2], and max() of the same array was NaN.
test('minMax: a NaN is both answers, wherever it stands', () => {
  assert.deepEqual(minMax([NaN, 1, 2]), [NaN, NaN]);
  assert.deepEqual(minMax([1, NaN, 2]), [NaN, NaN]);
  assert.deepEqual(minMax([1, 2, NaN]), [NaN, NaN]);
  assert.deepEqual(minMax(once([Infinity, NaN, -Infinity])), [NaN, NaN]);
});

test('minMax: with a NaN it is still [min(values), max(values)]', () => {
  for (const values of [
    [NaN, 1, 2],
    [1, NaN, 2],
    [2, 1, NaN],
    [NaN, NaN],
    [-Infinity, NaN, Infinity],
    [3, 1, 2],
  ]) {
    assert.deepEqual(minMax(values), [min(values), max(values)]);
  }
});

test('minMax: a string or a bigint is never taken for a NaN', () => {
  assert.deepEqual(minMax(['b', 'NaN', 'a']), ['NaN', 'b']);
  assert.deepEqual(minMax([2n, 1n, 3n]), [1n, 3n]);
});

test('minMax: strings and bigints work as they do under <', () => {
  assert.deepEqual(minMax(['b', 'a', 'c']), ['a', 'c']);
  assert.deepEqual(minMax([2n, 1n, 3n]), [1n, 3n]);
});

test('minMax: past the size that overflows an argument list', () => {
  const n = 500_000;
  const values = Array.from({ length: n }, (_, i) => (i * 3) % n);
  assert.deepEqual(minMax(values), [0, n - 1]);
});

// gcd, lcm ----------------------------------------------------------------------

function gcdPair(a: any, b: any) {
  let x = BigInt(a);
  let y = BigInt(b);
  if (x < 0n) x = -x;
  if (y < 0n) y = -y;
  while (y !== 0n) [x, y] = [y, x % y];
  return x;
}

test('gcd: the empty input and the zeros', () => {
  assert.equal(gcd([]), 0);
  assert.equal(gcd(once([])), 0);
  assert.equal(gcd([0]), 0);
  assert.equal(gcd([0, 0]), 0);
  assert.equal(gcd([0, 5]), 5);
  assert.equal(gcd([5, 0]), 5);
});

test('gcd: never negative, and -0 answers as 0', () => {
  assert.equal(gcd([-4, 6]), 2);
  assert.equal(gcd([-4, -6]), 2);
  assert.equal(gcd([-5]), 5);
  assert.ok(Object.is(gcd([-0]), 0));
  assert.ok(Object.is(gcd([0, -0]), 0));
  assert.equal(gcd([-7, -0]), 7);
});

test('gcd: every iterable shape', () => {
  assert.equal(gcd(once([4, 6])), 2);
  assert.equal(gcd(new Set([4, 6])), 2);
  assert.equal(gcd(new Map([[0, 4]]).values()), 4);
  assert.equal(gcd(new Int32Array([4, 6])), 2);
});

test('gcd: closes the source at the first prefix whose gcd is 1', () => {
  const source = new Source([6, 9, 4, 100, 200]);
  assert.equal(gcd(source), 1);
  assert.equal(source.nexts, 3);
  assert.equal(source.returns, 1);
});

test('gcd: a closed generator has nothing left to give', () => {
  function* numbers() {
    yield 2;
    yield 3;
    yield 5;
  }
  const generator = numbers();
  assert.equal(gcd(generator), 1);
  assert.deepEqual([...generator], []);
});

test('gcd: an endless source stops once the gcd is 1', () => {
  function* multiples() {
    yield 6;
    yield 10;
    for (;;) yield 15;
  }
  assert.equal(gcd(multiples()), 1);
});

test('gcd: reads everything and does not close when the gcd stays above 1', () => {
  const source = new Source([4, 6, 8]);
  assert.equal(gcd(source), 2);
  assert.equal(source.nexts, 4);
  assert.equal(source.returns, 0);
});

test('gcd: agrees with a big-integer Euclid on seeded safe integers', () => {
  const next = seeded(2003);
  for (let round = 0; round < 2000; round++) {
    const sign = next() < 0.5 ? -1 : 1;
    const a = sign * Math.floor(next() * Number.MAX_SAFE_INTEGER);
    const b = Math.floor(next() * Number.MAX_SAFE_INTEGER);
    assert.equal(BigInt(gcd([a, b])), gcdPair(a, b), `${a} ${b}`);
  }
});

// "Integers only, everywhere" (docs/modules/math.md). Euclid's loop ends when
// the remainder is 0, and `a % NaN` is never 0: these used not to return.
const FOLD_NOT_INTEGERS = [NaN, Infinity, -Infinity, 1.5, 0.5, -2.25];
const FOLD_NOT_NUMBERS = ['4', 4n, null, undefined, [4], {}, true];

test('gcd: a number that is not an integer is a RangeError', () => {
  for (const bad of FOLD_NOT_INTEGERS) {
    assert.throws(() => gcd([bad]), RangeError, String(bad));
    assert.throws(() => gcd([6, bad]), RangeError, String(bad));
    assert.throws(() => gcd([bad, 6]), RangeError, String(bad));
    assert.throws(() => gcd(once([4, 6, bad])), /morfo\.gcd: .*integer/);
  }
});

test('gcd: a value that is not a number is a TypeError', () => {
  for (const bad of FOLD_NOT_NUMBERS) {
    assert.throws(() => gcd([bad as any]), TypeError, String(bad));
    assert.throws(() => gcd([6, bad as any]), /morfo\.gcd: .*number/);
  }
});

test('gcd: closes the source it stops reading at a bad value', () => {
  const source = new Source([4, NaN, 6]);
  assert.throws(() => gcd(source), RangeError);
  assert.equal(source.nexts, 2);
  assert.equal(source.returns, 1);
});

test('gcd: a bad value after the gcd reached 1 is never read', () => {
  assert.equal(gcd([3, 2, NaN]), 1);
});

test('gcd: an integer past Number.MAX_SAFE_INTEGER is still read', () => {
  assert.equal(gcd([2 ** 60, 2 ** 58]), 2 ** 58);
  assert.equal(gcd([Number.MAX_VALUE, 2 ** 970]), 2 ** 970);
});

test('lcm: a number that is not an integer is a RangeError', () => {
  for (const bad of FOLD_NOT_INTEGERS) {
    assert.throws(() => lcm([bad]), RangeError, String(bad));
    assert.throws(() => lcm([6, bad]), RangeError, String(bad));
    assert.throws(() => lcm([bad, 6]), RangeError, String(bad));
    assert.throws(() => lcm([bad, 0]), RangeError, String(bad));
    assert.throws(() => lcm(once([4, 6, bad])), /morfo\.lcm: .*integer/);
    // Past the limit the values are still read, for a 0, and still checked.
    assert.throws(() => lcm([2 ** 53, bad]), /morfo\.lcm: .*integer/);
  }
});

test('lcm: a value that is not a number is a TypeError', () => {
  for (const bad of FOLD_NOT_NUMBERS) {
    assert.throws(() => lcm([bad as any]), TypeError, String(bad));
    assert.throws(() => lcm([6, bad as any]), /morfo\.lcm: .*number/);
  }
});

test('lcm: a bad value after a zero is never read', () => {
  assert.equal(lcm([4, 0, NaN]), 0);
});

test('lcm: the empty input is 1 and any zero makes it 0', () => {
  assert.equal(lcm([]), 1);
  assert.equal(lcm(once([])), 1);
  assert.equal(lcm([0]), 0);
  assert.equal(lcm([4, 0, 6]), 0);
  assert.ok(Object.is(lcm([-0]), 0));
  assert.ok(Object.is(lcm([-4, -0]), 0));
});

test('lcm: never negative', () => {
  assert.equal(lcm([-4, 6]), 12);
  assert.equal(lcm([-4, -6]), 12);
  assert.equal(lcm([-5]), 5);
});

test('lcm: every iterable shape', () => {
  assert.equal(lcm(once([4, 6])), 12);
  assert.equal(lcm(new Set([4, 6])), 12);
  assert.equal(lcm(new Map([[0, 4]]).values()), 4);
});

test('lcm: closes the source at the first zero', () => {
  const source = new Source([4, 0, 6, 8]);
  assert.equal(lcm(source), 0);
  assert.equal(source.nexts, 2);
  assert.equal(source.returns, 1);
  function* numbers() {
    yield 0;
    yield 1;
  }
  const generator = numbers();
  lcm(generator);
  assert.deepEqual([...generator], []);
});

test('lcm: divides before it multiplies, so a safe answer stays exact', () => {
  assert.equal(lcm([2 ** 30 * 3, 2 ** 30 * 5]), 2 ** 30 * 15);
  assert.equal(lcm([2 ** 52, 2 ** 52]), 2 ** 52);
  assert.equal(lcm([94906267, 94906267]), 94906267);
});

test('lcm: agrees with big-integer arithmetic while the answer is safe', () => {
  const next = seeded(4001);
  let checked = 0;
  for (let round = 0; round < 3000; round++) {
    const a = 1 + Math.floor(next() * 2 ** 24);
    const b = 1 + Math.floor(next() * 2 ** 24);
    const expected = (BigInt(a) * BigInt(b)) / gcdPair(a, b);
    if (expected <= BigInt(Number.MAX_SAFE_INTEGER)) {
      assert.equal(BigInt(lcm([a, -b])), expected, `${a} ${b}`);
      checked++;
    }
  }
  assert.ok(checked > 2000);
});

test('lcm: an answer past Number.MAX_SAFE_INTEGER is a RangeError', () => {
  const past = /morfo\.lcm: .*Number\.MAX_SAFE_INTEGER/;
  assert.throws(() => lcm([2 ** 31, 2 ** 31 - 1, 2 ** 29 - 3]), RangeError);
  assert.throws(() => lcm([2 ** 31, 2 ** 31 - 1, 2 ** 29 - 3]), past);
  assert.throws(() => lcm([2 ** 53 - 1, 2]), RangeError);
  assert.throws(() => lcm([2 ** 53]), RangeError);
  assert.throws(() => lcm(once([3, 2 ** 53 - 1, 2])), RangeError);
});

test('lcm: the last safe integer is an answer, and the sign does not count', () => {
  assert.equal(lcm([2 ** 53 - 1]), 2 ** 53 - 1);
  assert.equal(lcm([-(2 ** 53 - 1), 1, 2 ** 53 - 1]), 2 ** 53 - 1);
  assert.equal(lcm([6361, 69431, 20394401]), 2 ** 53 - 1);
});

test('lcm: a zero after the answer has passed the limit still makes it 0', () => {
  assert.equal(lcm([2 ** 31, 2 ** 31 - 1, 2 ** 29 - 3, 0]), 0);
  assert.equal(lcm([2 ** 53, 0]), 0);
});

test('lcm: 1 to 1000, whose lcm is past every double, returns', () => {
  const values = Array.from({ length: 1000 }, (_, i) => i + 1);
  assert.throws(() => lcm(values), RangeError);
});

test('lcm: big-integer arithmetic decides between an answer and an error', () => {
  const next = seeded(4002);
  let answers = 0;
  let errors = 0;
  for (let round = 0; round < 3000; round++) {
    const a = 1 + Math.floor(next() * 2 ** 30);
    const b = 1 + Math.floor(next() * 2 ** 30);
    const expected = (BigInt(a) * BigInt(b)) / gcdPair(a, b);
    if (expected <= BigInt(Number.MAX_SAFE_INTEGER)) {
      assert.equal(BigInt(lcm([a, b])), expected, `${a} ${b}`);
      answers++;
    } else {
      assert.throws(() => lcm([a, b]), RangeError, `${a} ${b}`);
      errors++;
    }
  }
  assert.ok(answers > 100 && errors > 100, `${answers} ${errors}`);
});

// idiv --------------------------------------------------------------------------

test('idiv: the quotient, truncated toward zero', () => {
  assert.equal(idiv(7, 2), 3);
  assert.equal(idiv(-7, 2), -3);
  assert.equal(idiv(7, -2), -3);
  assert.equal(idiv(-7, -2), 3);
  assert.equal(idiv(6, 3), 2);
});

test('idiv: is Math.trunc(a / b), infinities and fractions included', () => {
  assert.equal(idiv(1, 0), Infinity);
  assert.equal(idiv(-1, 0), -Infinity);
  assert.ok(Number.isNaN(idiv(0, 0)));
  assert.equal(idiv(7.5, 2), 3);
});

test('idiv: agrees with big-integer truncation on seeded safe integers', () => {
  const next = seeded(611);
  for (let round = 0; round < 20000; round++) {
    const a = Math.floor((next() - 0.5) * 2 * Number.MAX_SAFE_INTEGER);
    const b =
      (next() < 0.5 ? -1 : 1) * (1 + Math.floor(next() * 2 ** (next() * 53)));
    const expected = Number(BigInt(a) / BigInt(b));
    // + 0 because the sign of a zero quotient is not the question here.
    assert.equal(idiv(a, b) + 0, expected + 0, `${a} / ${b}`);
  }
});

test('idiv: a multiple just above a quotient near the top of the safe range', () => {
  const b = 94906266;
  const k = 94906265;
  assert.equal(idiv(b * k - 1, b), k - 1);
  assert.equal(idiv(b * k, b), k);
  assert.equal(idiv(Number.MAX_SAFE_INTEGER, 1), Number.MAX_SAFE_INTEGER);
  assert.equal(idiv(Number.MAX_SAFE_INTEGER, Number.MAX_SAFE_INTEGER - 1), 1);
});

// popcount, trailingZeros, bitWidth ----------------------------------------------

function randomInt32s(seed: any, count_: any) {
  const next = seeded(seed);
  return Array.from({ length: count_ }, () => (next() * 2 ** 32) | 0);
}

const bitsOf = (n: any) => (n >>> 0).toString(2).padStart(32, '0');
const OUT_OF_DOMAIN = [
  0.5,
  -1.5,
  2 ** 31,
  -(2 ** 31) - 1,
  2 ** 32,
  2 ** 53,
  NaN,
  Infinity,
  -Infinity,
];
const NOT_NUMBERS = ['5', null, undefined, true, [], {}];

for (const [name, f] of [
  ['popcount', popcount],
  ['trailingZeros', trailingZeros],
  ['bitWidth', bitWidth],
] as const) {
  test(`${name}: outside 32 bits or with a fraction is a RangeError`, () => {
    for (const n of OUT_OF_DOMAIN) {
      assert.throws(() => f(n), RangeError, String(n));
    }
  });

  test(`${name}: anything that is not a number is an error, never a truncation`, () => {
    for (const n of NOT_NUMBERS) {
      assert.throws(() => untyped(f)(n), RangeError, String(n));
    }
    assert.throws(() => untyped(f)());
    assert.throws(() => untyped(f)(1n));
  });

  test(`${name}: -0 is 0`, () => {
    assert.equal(f(-0), f(0));
  });
}

test('popcount: the boundaries', () => {
  assert.equal(popcount(0), 0);
  assert.equal(popcount(1), 1);
  assert.equal(popcount(2 ** 31 - 1), 31);
  assert.equal(popcount(-1), 32);
  assert.equal(popcount(-(2 ** 31)), 1);
  assert.equal(popcount(-2), 31);
  assert.equal(popcount(0x55555555), 16);
  assert.equal(popcount(-1431655766), 16);
});

test('popcount: agrees with the digits of the binary form', () => {
  for (const n of randomInt32s(77, 20000)) {
    assert.equal(popcount(n), bitsOf(n).replaceAll('0', '').length, String(n));
  }
});

test('trailingZeros: the boundaries, zero being the width', () => {
  assert.equal(trailingZeros(0), 32);
  assert.equal(trailingZeros(1), 0);
  assert.equal(trailingZeros(8), 3);
  assert.equal(trailingZeros(-1), 0);
  assert.equal(trailingZeros(-8), 3);
  assert.equal(trailingZeros(-(2 ** 31)), 31);
  assert.equal(trailingZeros(2 ** 30), 30);
});

test('trailingZeros: agrees with the digits of the binary form', () => {
  for (const n of randomInt32s(78, 20000)) {
    if (n === 0) continue;
    const digits = bitsOf(n);
    assert.equal(
      trailingZeros(n),
      digits.length - 1 - digits.lastIndexOf('1'),
      String(n),
    );
  }
  for (let e = 0; e < 31; e++) assert.equal(trailingZeros(2 ** e), e);
});

test('bitWidth: the boundaries, a negative being 32', () => {
  assert.equal(bitWidth(0), 0);
  assert.equal(bitWidth(1), 1);
  assert.equal(bitWidth(10), 4);
  assert.equal(bitWidth(2 ** 31 - 1), 31);
  assert.equal(bitWidth(-1), 32);
  assert.equal(bitWidth(-(2 ** 31)), 32);
});

test('bitWidth: agrees with the length of the binary form', () => {
  for (const n of randomInt32s(79, 20000)) {
    const expected = n < 0 ? 32 : n === 0 ? 0 : n.toString(2).length;
    assert.equal(bitWidth(n), expected, String(n));
  }
  for (let e = 0; e < 31; e++) assert.equal(bitWidth(2 ** e), e + 1);
});

// modPow ------------------------------------------------------------------------

function powerMod(base: bigint, exp: bigint, mod: bigint) {
  let result = 1n % mod;
  const reduced = ((base % mod) + mod) % mod;
  for (let i = 0n; i < exp; i++) result = (result * reduced) % mod;
  return result;
}

test('modPow: numbers answer as numbers, bigints as bigints', () => {
  assert.equal(modPow(2, 10, 1000), 24);
  assert.equal(typeof modPow(2, 10, 1000), 'number');
  assert.equal(modPow(2n, 10n, 1000n), 24n);
  assert.equal(typeof modPow(2n, 10n, 1000n), 'bigint');
});

test('modPow: the result is in [0, mod), a negative base reduced first', () => {
  assert.equal(modPow(-2, 3, 5), 2);
  assert.equal(modPow(-2n, 3n, 5n), 2n);
  assert.equal(modPow(-5, 3, 5), 0);
  assert.equal(modPow(-1, 1, 2 ** 40), 2 ** 40 - 1);
});

test('modPow: exp 0 is 1 % mod, mod 1 is 0 for every input', () => {
  assert.equal(modPow(0, 0, 5), 1);
  assert.equal(modPow(7, 0, 1), 0);
  assert.equal(modPow(0n, 0n, 5n), 1n);
  assert.equal(modPow(7n, 0n, 1n), 0n);
  assert.equal(modPow(7, 5, 1), 0);
  assert.equal(modPow(-7, 5, 1), 0);
});

test('modPow: mixing the two types is a TypeError', () => {
  const f = untyped(modPow);
  for (const args of [
    [2n, 3, 5],
    [2, 3n, 5],
    [2, 3, 5n],
    [2n, 3n, 5],
    [2n, 3, 5n],
    [2, 3n, 5n],
  ]) {
    assert.throws(() => f(...args), TypeError, String(args));
  }
});

test('modPow: anything but numbers and bigints is a TypeError', () => {
  const f = untyped(modPow);
  assert.throws(() => f('2', 3, 5), TypeError);
  assert.throws(() => f(2, '3', 5), TypeError);
  assert.throws(() => f(2, 3), TypeError);
  assert.throws(() => f(null, 3, 5), TypeError);
});

test('modPow: mod below 1 and a negative exp are RangeErrors, in both types', () => {
  assert.throws(() => modPow(2, 3, 0), RangeError);
  assert.throws(() => modPow(2, 3, -5), RangeError);
  assert.throws(() => modPow(2, -1, 5), RangeError);
  assert.throws(() => modPow(2n, 3n, 0n), RangeError);
  assert.throws(() => modPow(2n, 3n, -5n), RangeError);
  assert.throws(() => modPow(2n, -1n, 5n), RangeError);
});

test('modPow: a number must be a safe integer', () => {
  for (const bad of [0.5, NaN, Infinity, 2 ** 53]) {
    assert.throws(() => modPow(bad, 1, 5), RangeError, String(bad));
    assert.throws(() => modPow(1, bad, 5), RangeError, String(bad));
    assert.throws(() => modPow(1, 1, bad), RangeError, String(bad));
  }
});

test('modPow: agrees with repeated multiplication over small numbers', () => {
  for (let base = -6; base <= 6; base++) {
    for (let exp = 0; exp <= 9; exp++) {
      for (let mod = 1; mod <= 13; mod++) {
        const expected = powerMod(BigInt(base), BigInt(exp), BigInt(mod));
        assert.equal(modPow(base, exp, mod), Number(expected));
        assert.equal(modPow(BigInt(base), BigInt(exp), BigInt(mod)), expected);
      }
    }
  }
});

test('modPow: exact either side of the modulus where a double stops holding a product', () => {
  for (const mod of [94906264, 94906265, 94906266, 94906267, 94906297]) {
    for (const [base, exp] of [
      [mod - 1, 2],
      [mod - 2, 3],
      [mod - 1, 1001],
      [123456789, 37],
    ]) {
      const expected = powerMod(BigInt(base), BigInt(exp), BigInt(mod));
      assert.equal(
        modPow(base, exp, mod),
        Number(expected),
        `${base} ${exp} ${mod}`,
      );
    }
  }
});

test('modPow: the moduli contests use, and the largest safe one', () => {
  const big = Number.MAX_SAFE_INTEGER;
  const bigAsBigint = BigInt(big);
  for (const mod of [1_000_000_007, 998_244_353, big]) {
    for (const [base, exp] of [
      [2, 200],
      [mod - 1, 3],
      [mod - 2, 999],
      [-3, 77],
    ]) {
      assert.equal(
        modPow(base, exp, mod),
        Number(powerMod(BigInt(base), BigInt(exp), BigInt(mod))),
      );
    }
  }
  assert.equal(modPow(big, big, big), 0);
  assert.equal(modPow(big - 1, 2, big), 1);
  assert.equal(modPow(bigAsBigint, 2n, bigAsBigint), 0n);
});

test('modPow: a Fermat identity far past any exponent a loop could walk', () => {
  const p = 1_000_000_007;
  assert.equal(modPow(3, p - 1, p), 1);
  assert.equal(modPow(7, Number.MAX_SAFE_INTEGER - 1, 2), 1);
  const q = 2n ** 127n - 1n;
  assert.equal(modPow(3n, q - 1n, q), 1n);
  assert.equal(modPow(2n, 10n ** 300n, 2n ** 521n - 1n) > 0n, true);
});
