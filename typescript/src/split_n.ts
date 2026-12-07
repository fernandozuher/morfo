/**
 * Splits `s` on `sep` into **at most `n` pieces**, the last one holding
 * the rest of the string unsplit — Go's strings.SplitN, in its order.
 *
 * TypeScript's own `s.split(sep, n)` takes a limit and means something
 * else by it: it stops after `n` pieces and **throws the rest away**, so
 * `'a,b,c,d'.split(',', 2)` is ['a', 'b'], not ['a', 'b,c,d']. The fold
 * that gets it right splits everything and joins the tail back,
 * allocating every piece of the tail to glue them together again.
 * splitN stops searching after n - 1 separators.
 *
 * `n` must be an integer of at least 1, and `n === 1` gives the whole
 * string as one piece. Fewer separators than n - 1 give as many pieces
 * as there are, never padded. Empty pieces are kept: 'a,,b' on ','
 * gives 'a', '', 'b'. `sep` is literal text, never a pattern, and an
 * empty `sep` is a RangeError. O(len(s)).
 *
 *   const [key, value] = splitN(line, '=', 2);
 *
 * See docs/modules/strings.md.
 */
export function splitN(s: string, sep: string, n: number): string[] {
  if (!Number.isInteger(n) || n < 1) {
    throw new RangeError(
      `morfo.splitN: n must be an integer of at least 1, got ${n}`,
    );
  }
  if (sep.length === 0) {
    throw new RangeError('morfo.splitN: sep must not be empty');
  }

  const pieces: string[] = [];
  let from = 0;
  while (pieces.length < n - 1) {
    const at = s.indexOf(sep, from);
    if (at === -1) {
      break;
    }
    pieces.push(s.slice(from, at));
    from = at + sep.length;
  }
  pieces.push(s.slice(from));
  return pieces;
}
