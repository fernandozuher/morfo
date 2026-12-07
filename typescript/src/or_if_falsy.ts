/**
 * Determines if a value is falsy by morfo's definition.
 * Falsy: false, 0, empty string, empty arrays/objects, null, undefined.
 */
function isFalsy(v: unknown): boolean {
  if (v === false || v === null || v === undefined) return true;
  // NaN is truthy, as it is in the other nine ports. JavaScript's own || calls
  // it falsy and this followed suit, which made it the one divergence in the
  // falsy set that no language forced. NaN is not the nothing of its type --
  // a float's zero is 0 -- it is what a calculation returns when it failed,
  // and coalescing on it hides the failure instead of filling an absence.
  if (typeof v === 'number') return v === 0;
  if (typeof v === 'bigint') return v === 0n;
  if (typeof v === 'string') return v === '';
  if (Array.isArray(v)) return v.length === 0;
  if (v instanceof Map || v instanceof Set) return v.size === 0;
  // Only a plain object is judged by its own keys. The previous check was
  // `typeof v === 'object' && Object.keys(v).length === 0`, which called a
  // populated Map, a Date, a RegExp and any class instance falsy, since
  // Object.keys reports own enumerable properties and those carry none.
  if (isPlainObject(v)) return Object.keys(v).length === 0;
  return false;
}

/** True for `{}` and `Object.create(null)`, false for every other object. */
function isPlainObject(v: unknown): v is Record<string, unknown> {
  if (typeof v !== 'object' || v === null) return false;
  const proto: unknown = Object.getPrototypeOf(v);
  return proto === Object.prototype || proto === null;
}

/**
 * Returns the first truthy argument, where falsy is: false, 0, empty string,
 * empty arrays/objects, and null/undefined.
 *
 * @param values - Values to check
 * @returns The first truthy value, or the last argument if every one is falsy
 *   (undefined when there are no arguments)
 *
 * @example
 * orIfFalsy(0, 10)              // returns 10
 * orIfFalsy("", "default")      // returns "default"
 * orIfFalsy(false, true)        // returns true
 * orIfFalsy([], [1, 2])         // returns [1, 2]
 */
export function orIfFalsy<T extends readonly unknown[]>(
  ...values: T
): T[number] {
  for (const v of values) {
    if (!isFalsy(v)) {
      return v;
    }
  }
  return values[values.length - 1];
}
