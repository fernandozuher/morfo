/**
 * Returns how many non-overlapping times `sub` occurs in `s`.
 *
 * The JavaScript fold is `s.split(sub).length - 1`, which allocates
 * every piece of the string to count the gaps between them — the whole
 * text copied to produce a number — and answers 1 for an empty `sub` on
 * a one-character string only by accident. The other fold,
 * `s.match(new RegExp(sub, 'g'))`, treats the text as a pattern, so a
 * '.' or a '(' in it counts the wrong thing or throws.
 *
 * Occurrences never overlap: countSubstring('aaa', 'aa') is 1, the
 * answer Python's str.count and Go's strings.Count give. An empty `sub`
 * is 0, **not** s.length + 1 — the empty string occurs everywhere, which
 * is a count nobody wants. A `sub` longer than `s` is 0.
 *
 * Counted in UTF-16 code units, JavaScript's own string element.
 *
 *   const gaps = countSubstring(line, '  ');
 *
 * See docs/modules/strings.md.
 */
export function countSubstring(s, sub) {
  if (sub.length === 0) {
    return 0;
  }

  let total = 0;
  let at = s.indexOf(sub);
  while (at !== -1) {
    total++;
    at = s.indexOf(sub, at + sub.length);
  }
  return total;
}
