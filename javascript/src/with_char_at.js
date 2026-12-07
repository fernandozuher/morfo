/**
 * Returns `s` with the character at `index` replaced by `c`, as a new
 * string.
 *
 * JavaScript strings are immutable, so `s[i] = c` is not an error but a
 * no-op — it assigns nothing and reports success in a non-strict module.
 * What the caller writes instead is the slice sandwich
 * `s.slice(0, i) + c + s.slice(i + 1)`, which is correct, unreadable,
 * and indexes UTF-16 code units: with one emoji earlier in the string it
 * replaces half of a surrogate pair and corrupts the text.
 *
 * `index` counts code points, as reverse() does. A negative index is a
 * RangeError rather than a position counted from the end — a string
 * index that silently wraps is a bug factory — and so is one past the
 * end, or a `c` that is not exactly one character. The original is never
 * modified; the name says so.
 *
 *   const masked = withCharAt(card, 0, '*');
 *
 * See docs/modules/strings.md.
 */
export function withCharAt(s, index, c) {
  if (!Number.isInteger(index) || index < 0) {
    throw new RangeError(
      `morfo.withCharAt: index must be a non-negative integer, got ${index}`,
    );
  }
  if ([...c].length !== 1) {
    throw new RangeError('morfo.withCharAt: c must be exactly one character');
  }

  const characters = [...s];
  if (index >= characters.length) {
    throw new RangeError(
      `morfo.withCharAt: index ${index} is past the end of a ${characters.length}-character string`,
    );
  }

  characters[index] = c;
  return characters.join('');
}
