/**
 * Throws unless `value` is an integer: the domain of the folds over
 * integers ("Integers only, everywhere", docs/modules/math.md).
 *
 * A number that is not one — a NaN, an infinity, a fraction — is a
 * RangeError, as it is in popcount and modPow; a value that is not a
 * number at all, a string or a bigint, is a TypeError. An integer past
 * Number.MAX_SAFE_INTEGER passes: it is one, though its neighbours have no
 * number of their own.
 *
 * `caller` is the function's name, for the message. Not part of the
 * package's surface.
 */
export function checkInteger(caller: string, value: unknown): void {
  if (typeof value !== 'number') {
    const kind = value === null ? 'null' : typeof value;
    throw new TypeError(`morfo.${caller}: values must be numbers, got ${kind}`);
  }
  if (!Number.isInteger(value)) {
    throw new RangeError(
      `morfo.${caller}: values must be integers, got ${value}`,
    );
  }
}
