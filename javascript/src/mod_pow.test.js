import test from 'node:test';
import assert from 'node:assert/strict';
import { modPow } from './mod_pow.js';

// The reference: square and multiply over BigInt, the result in [0, mod).
function reference(base, exp, mod) {
  let result = 1n % mod;
  let b = ((base % mod) + mod) % mod;
  for (let e = exp; e > 0n; e >>= 1n) {
    if (e & 1n) result = (result * b) % mod;
    b = (b * b) % mod;
  }
  return result;
}

// A deterministic generator, so a failure names a reproducible case.
function rng(seed) {
  let s = seed >>> 0;
  return () => {
    s = (Math.imul(s, 1664525) + 1013904223) >>> 0;
    return s / 2 ** 32;
  };
}

test('modPow raises and reduces', () => {
  assert.equal(modPow(3, 200, 1_000_000_007), 136318165);
  assert.equal(modPow(2, 10, 1000), 24);
  assert.equal(modPow(7, 1, 13), 7);
  assert.equal(modPow(3n, 200n, 1_000_000_007n), 136318165n);
});

test('a negative base is reduced first, so the result is in [0, mod)', () => {
  assert.equal(modPow(-2, 3, 5), 2);
  assert.equal(modPow(-2n, 3n, 5n), 2n);
  assert.equal(modPow(-1, 1, 1_000_000_007), 1_000_000_006);
});

test('exp 0 gives 1 % mod, and mod 1 gives 0 for every input', () => {
  assert.equal(modPow(5, 0, 7), 1);
  assert.equal(modPow(0, 0, 7), 1);
  assert.equal(modPow(5, 0, 1), 0);
  assert.equal(modPow(5, 9, 1), 0);
  assert.equal(modPow(-5, 9, 1), 0);
  assert.equal(modPow(5n, 0n, 1n), 0n);
  assert.equal(modPow(0n, 0n, 9n), 1n);
});

test('the result type follows the inputs', () => {
  assert.equal(typeof modPow(2, 5, 7), 'number');
  assert.equal(typeof modPow(2, 5, 2 ** 52), 'number');
  assert.equal(typeof modPow(2n, 5n, 7n), 'bigint');
});

test('mixing numbers and bigints is a TypeError', () => {
  assert.throws(() => modPow(2n, 5, 7), TypeError);
  assert.throws(() => modPow(2, 5n, 7), TypeError);
  assert.throws(() => modPow(2, 5, 7n), TypeError);
  assert.throws(() => modPow('2', 5, 7), TypeError);
});

test('mod below 1 and a negative exp are RangeErrors', () => {
  assert.throws(() => modPow(2, 5, 0), RangeError);
  assert.throws(() => modPow(2, 5, -7), RangeError);
  assert.throws(() => modPow(2, -1, 7), RangeError);
  assert.throws(() => modPow(2n, 5n, 0n), RangeError);
  assert.throws(() => modPow(2n, -1n, 7n), RangeError);
});

test('a fraction, NaN, Infinity or an unsafe number is a RangeError', () => {
  assert.throws(() => modPow(2.5, 5, 7), RangeError);
  assert.throws(() => modPow(2, 1.5, 7), RangeError);
  assert.throws(() => modPow(2, 5, 7.5), RangeError);
  assert.throws(() => modPow(NaN, 5, 7), RangeError);
  assert.throws(() => modPow(2, Infinity, 7), RangeError);
  assert.throws(() => modPow(2 ** 53, 5, 7), RangeError);
  assert.throws(() => modPow(2, 5, 2 ** 53), RangeError);
});

test('the products stay exact on both sides of sqrt(2^53)', () => {
  // 94906265 is the largest modulus whose residues multiply exactly in a
  // double; one above it the number loop would round.
  for (const mod of [94906265, 94906266, 94906267, 1_000_000_007]) {
    const base = mod - 1;
    assert.equal(modPow(base, 2, mod), 1, `mod = ${mod}`);
    assert.equal(
      modPow(base - 1, 3, mod),
      Number(reference(BigInt(base - 1), 3n, BigInt(mod))),
      `mod = ${mod}`,
    );
  }
});

test('modPow agrees with a BigInt loop on random numbers', () => {
  const random = rng(42);
  const draw = (limit) => Math.floor(random() * limit);
  for (let i = 0; i < 3000; i++) {
    // Moduli under, around and far above 2^26.5, up to the safe limit.
    const scale = [100, 2 ** 26, 2 ** 27, 2 ** 40, Number.MAX_SAFE_INTEGER][
      i % 5
    ];
    const mod = 1 + draw(scale);
    const base = draw(2 * Number.MAX_SAFE_INTEGER) - Number.MAX_SAFE_INTEGER;
    const exp = draw(i % 2 ? 1e6 : Number.MAX_SAFE_INTEGER);
    const got = modPow(base, exp, mod);
    const want = Number(reference(BigInt(base), BigInt(exp), BigInt(mod)));
    assert.equal(got, want, `modPow(${base}, ${exp}, ${mod})`);
    assert.ok(got >= 0 && got < mod);
  }
});

test('modPow agrees with a BigInt loop on huge bigints', () => {
  const random = rng(7);
  const bigDraw = (bits) => {
    let v = 0n;
    for (let b = 0; b < bits; b += 30) {
      v = (v << 30n) | BigInt(Math.floor(random() * 2 ** 30));
    }
    return v;
  };
  for (let i = 0; i < 300; i++) {
    const mod = 1n + bigDraw(30 + (i % 10) * 60);
    const base = (i % 3 === 0 ? -1n : 1n) * bigDraw(700);
    const exp = bigDraw(10 + (i % 7) * 40);
    const got = modPow(base, exp, mod);
    assert.equal(got, reference(base, exp, mod));
    assert.ok(got >= 0n && got < mod);
  }
  // A Mersenne prime modulus: Fermat's little theorem.
  const p = 2n ** 127n - 1n;
  assert.equal(modPow(3n, p - 1n, p), 1n);
});
