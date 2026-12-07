/**
 * Returns `s` with its characters in the opposite order, as a new string.
 *
 * The reflex `s.split('').reverse().join('')` splits on UTF-16 code
 * units and tears every non-BMP character in half: an emoji comes back as
 * two replacement characters, and the bug survives every test written
 * with ASCII. reverse spreads the string instead, which iterates code
 * points, so what the caller stops having to know is that the two differ.
 *
 * Combining marks are not preserved as units — a grapheme cluster
 * reverses into its parts, the caveat every host's own reverse carries.
 * The empty string reverses to itself.
 *
 *   const backwards = reverse(word);
 *
 * See docs/modules/strings.md.
 */
export function reverse(s: string): string {
  return [...s].reverse().join('');
}
