/**
 * Returns how many non-overlapping occurrences of `sub` appear in `s`,
 * scanning left to right.
 *
 * The TypeScript fold is `s.split(sub).length - 1`, which allocates every
 * piece of the string to count the gaps between them, and which answers 0
 * for an empty `s` only by accident. The other reflex, a `matchAll` with
 * a pattern built from `sub`, needs the regular-expression escape nobody
 * remembers. countSubstring is a scan: O(1) space, no allocation, and
 * `sub` is a literal throughout.
 *
 * Overlaps are never counted — countSubstring('aaa', 'aa') is 1, the same
 * answer Python's str.count and Go's strings.Count give. An empty `sub`
 * is 0, not s.length + 1: the empty string occurs everywhere, which is a
 * count nobody wants. The unit is the UTF-16 code unit, the host's own
 * string element.
 *
 *   const gaps = countSubstring(line, '  ');
 *
 * See docs/modules/strings.md.
 */
export function countSubstring(s: string, sub: string): number {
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
