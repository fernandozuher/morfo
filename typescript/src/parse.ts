/**
 * Applies `parser` to `token` and rejects a NaN result.
 *
 * The parser is caller-supplied, so morfo cannot ask it whether the token
 * was well-formed — but the common ones report failure by returning NaN
 * rather than throwing: `Number('x')`, `parseInt('x')` and
 * `parseFloat('x')` all do. Left alone that is the silent-wrong-answer
 * path the tokenizer already refuses at end of input, one step later:
 * `read(Number)` handed back a NaN that spread through every later
 * arithmetic result instead of naming the token that caused it.
 *
 * `'NaN'` is let through as the one token that asks for NaN outright.
 *
 * Parsers that throw on bad input (`BigInt`) or cannot fail (`String`)
 * pass through untouched.
 */
export function applyParser<T>(parser: (token: string) => T, token: string): T {
  const value = parser(token);
  if (typeof value === 'number' && Number.isNaN(value) && token !== 'NaN') {
    throw new Error(`morfo: cannot parse "${token}" as a number`);
  }
  return value;
}
