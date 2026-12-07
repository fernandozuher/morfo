// The largest modulus whose residues multiply exactly in a double:
// floor(sqrt(2^53)), so (mod - 1)^2 stays below Number.MAX_SAFE_INTEGER.
const EXACT_PRODUCT_LIMIT = 94906265;

/**
 * Returns `base` raised to `exp`, modulo `mod`, without ever building
 * the power: square and multiply, taking the remainder after every
 * product.
 *
 * JavaScript has no modular power, so it is written by hand at every
 * call site, and the obvious version is wrong twice. `base ** exp % mod`
 * builds the whole power first, which loses precision past 2^53 and
 * reaches Infinity long before a contest exponent; and the loop written
 * over numbers multiplies two residues that stop being exact once `mod`
 * passes about 9.5 * 10^7, so the common modulus 10^9 + 7 silently
 * answers wrong. modPow() switches to BigInt for its products from that
 * point on, so every safe-integer modulus is exact.
 *
 * Takes three numbers or three bigints, and answers in the same type;
 * mixing the two is a TypeError, as `1n + 1` is. A number must be a safe
 * integer. The result is always in [0, mod): a negative `base` is
 * reduced first, so modPow(-2, 3, 5) is 2, not -3. `mod` must be at
 * least 1 and `exp` at least 0, or it throws RangeError — a negative
 * exponent would be a modular inverse, which is another operation.
 * modPow(b, 0, m) is 1 % m: 1, or 0 when `mod` is 1.
 *
 *   const hash = modPow(31, n, 1_000_000_007);
 *   const big = modPow(2n, 10n ** 18n, 2n ** 61n - 1n);
 *
 * See docs/modules/math.md.
 */
export function modPow(base, exp, mod) {
  const kind = typeof base;
  if (
    (kind !== 'number' && kind !== 'bigint') ||
    typeof exp !== kind ||
    typeof mod !== kind
  ) {
    throw new TypeError(
      'morfo.modPow: base, exp and mod must be all numbers or all bigints',
    );
  }

  if (kind === 'bigint') {
    return modPowBig(base, exp, mod);
  }

  for (const [name, value] of [
    ['base', base],
    ['exp', exp],
    ['mod', mod],
  ]) {
    if (!Number.isSafeInteger(value)) {
      throw new RangeError(
        `morfo.modPow: ${name} must be a safe integer, got ${value}`,
      );
    }
  }
  checkBounds(exp, mod, 0, 1);

  if (mod > EXACT_PRODUCT_LIMIT) {
    return Number(modPowBig(BigInt(base), BigInt(exp), BigInt(mod)));
  }

  let result = 1 % mod;
  let b = ((base % mod) + mod) % mod;
  let e = exp;
  while (e > 0) {
    if (e % 2 === 1) {
      result = (result * b) % mod;
    }
    b = (b * b) % mod;
    e = Math.floor(e / 2);
  }
  return result;
}

function modPowBig(base, exp, mod) {
  checkBounds(exp, mod, 0n, 1n);
  let result = 1n % mod;
  let b = ((base % mod) + mod) % mod;
  let e = exp;
  while (e > 0n) {
    if (e & 1n) {
      result = (result * b) % mod;
    }
    b = (b * b) % mod;
    e >>= 1n;
  }
  return result;
}

function checkBounds(exp, mod, zero, one) {
  if (mod < one) {
    throw new RangeError(`morfo.modPow: mod must be at least 1, got ${mod}`);
  }
  if (exp < zero) {
    throw new RangeError(`morfo.modPow: exp must not be negative, got ${exp}`);
  }
}
