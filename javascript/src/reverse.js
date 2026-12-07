/**
 * Returns `s` with its characters in the opposite order, as a new
 * string.
 *
 * The reflex `s.split('').reverse().join('')` splits on UTF-16 code
 * units, so it tears every non-BMP character in half: an emoji or a rare
 * CJK ideograph comes back as two lone surrogates, which print as
 * replacement characters. reverse() iterates `[...s]`, which walks code
 * points, so those survive.
 *
 * Code points, not grapheme clusters: a combining mark reverses away
 * from the letter it was on, the same caveat every host's own reverse
 * carries. Empty input gives the empty string.
 *
 *   const backwards = reverse(word);
 *
 * See docs/modules/strings.md.
 */
export function reverse(s) {
  return [...s].reverse().join('');
}
