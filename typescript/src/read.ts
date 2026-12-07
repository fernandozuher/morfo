import { applyParser } from './parse.ts';
import { nextToken } from './tokenizer.ts';

type Parser<T> = (token: string) => T;

/**
 * Reads a single whitespace-delimited token, cast with `parser`. Given
 * several parsers, reads one token per parser and returns them as a
 * typed, destructurable tuple — one call where a scanf line would read
 * many. Or, given a count `n` as the first argument, reads `n` tokens
 * into an array (cast, optionally collected into a container).
 *
 *   const raw = read(String);                          // string
 *   const n = read(Number);                              // number
 *   const [s, k] = read(String, Number);                 // [string, number]
 *   const vec = read(5, Number);                          // number[]
 *   const set = read(3, String, (a) => new Set(a));       // Set<string>
 *
 * `parser` is always required — there is no default cast, and TypeScript
 * cannot infer a type from the receiving variable's declaration alone.
 *
 * Any number of parsers: the tuple's type is each parser's result, in
 * order. reduceMany keeps an overload per arity, since its operations and
 * seeds interleave and each seed types its operation.
 */
export function read<T>(parser: Parser<T>): T;
export function read<
  P extends readonly [Parser<unknown>, Parser<unknown>, ...Parser<unknown>[]],
>(...parsers: P): { -readonly [K in keyof P]: ReturnType<P[K]> };
export function read<T>(n: number, parser: Parser<T>): T[];
export function read<T, C>(
  n: number,
  parser: Parser<T>,
  container: (values: T[]) => C,
): C;
export function read(...args: unknown[]): unknown {
  if (typeof args[0] !== 'number') {
    if (args.length > 1) {
      return args.map((parser) =>
        applyParser(parser as Parser<unknown>, nextToken()),
      );
    }
    return applyParser(args[0] as Parser<unknown>, nextToken());
  }

  const [n, parser, container] = args as [
    number,
    Parser<unknown>,
    ((values: unknown[]) => unknown) | undefined,
  ];
  if (!parser) {
    throw new TypeError(
      'morfo.read: a parser is required (e.g. read(n, String))',
    );
  }
  // The count as Array.from({ length: n }) reads one: no fraction, and none
  // below zero. The array grows with the tokens read, so a count far past
  // the input ends at the end of input.
  const count = Math.min(
    Math.max(Math.trunc(n) || 0, 0),
    Number.MAX_SAFE_INTEGER,
  );
  const values: unknown[] = [];
  for (let i = 0; i < count; i++) values.push(applyParser(parser, nextToken()));
  return container ? container(values) : values;
}
