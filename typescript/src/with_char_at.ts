/**
 * Returns `s` with the character at code-point index `i` replaced by `c`,
 * as a new string. `s` is never modified — the name says so.
 *
 * TypeScript's string is immutable, so the fold is the slice sandwich
 * `s.slice(0, i) + c + s.slice(i + 1)`: correct for the BMP, unreadable,
 * rewritten from scratch each time, and indexed in UTF-16 code units, so
 * one emoji earlier in the string silently shifts every position after
 * it. withCharAt walks code points, so `i` means what the caller thinks.
 *
 * A negative `i` is an error, never counted from the end — a string index
 * that silently wraps is a bug factory — and so is an `i` past the end.
 * `c` must be exactly one code point.
 *
 *   const masked = withCharAt(card, 0, '*');
 *
 * See docs/modules/strings.md.
 */
export function withCharAt(s: string, i: number, c: string): string {
  if (!Number.isInteger(i) || i < 0) {
    throw new RangeError(
      `morfo.withCharAt: index must be a non-negative integer, got ${i}`,
    );
  }

  if ([...c].length !== 1) {
    throw new RangeError(
      `morfo.withCharAt: expected exactly one character, got ${[...c].length}`,
    );
  }

  const points = [...s];
  if (i >= points.length) {
    throw new RangeError(
      `morfo.withCharAt: index ${i} is past the end of a ${points.length}-character string`,
    );
  }

  points[i] = c;
  return points.join('');
}
