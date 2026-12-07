import { applyParser } from './parse.js';
import { nextToken } from './tokenizer.js';

/**
 * Reads a single whitespace-delimited token, cast with `parser`.
 * Given several parsers, reads one token per parser and returns them as
 * a destructurable tuple — one call where a scanf line would read many.
 * Or, given a count `n` as the first argument, reads `n` tokens into an
 * array (cast, optionally collected into a container).
 *
 * The call dispatches on argument shape:
 *
 *   const raw = read(String);                 // one raw token
 *   const n = read(Number);                   // one token, cast
 *   const [s, k] = read(String, Number);      // one token per parser
 *   const vec = read(5, Number);              // 5 tokens, cast, array
 *   const set = read(3, String, (a) => new Set(a)); // 3 tokens into a Set
 *
 * `parser` is always required — there is no default cast, so a raw string
 * read must be requested explicitly with `read(String)`.
 */
export function read(...args) {
  if (typeof args[0] !== 'number') {
    if (args.length > 1) {
      return args.map((parser) => applyParser(parser, nextToken()));
    }
    const parser = args[0];
    if (parser === undefined) {
      throw new TypeError(
        'morfo.read: a parser is required (e.g. read(String) for a raw token)',
      );
    }
    return applyParser(parser, nextToken());
  }

  const [n, parser, container] = args;
  if (parser === undefined) {
    throw new TypeError(
      'morfo.read: a parser is required (e.g. read(5, String))',
    );
  }
  // The count as Array.from({ length: n }) reads one: no fraction, and none
  // below zero. The array grows with the tokens read, so a count far past
  // the input ends at the end of input.
  const count = Math.min(
    Math.max(Math.trunc(n) || 0, 0),
    Number.MAX_SAFE_INTEGER,
  );
  const values = [];
  for (let i = 0; i < count; i++) values.push(applyParser(parser, nextToken()));
  return container ? container(values) : values;
}
