import { applyParser } from './parse.ts';
import { nextLine } from './tokenizer.ts';

/**
 * Reads a full line and splits it on whitespace into an array, casting
 * each token with `parser` and optionally collecting the result into
 * `container`.
 *
 *   const words = readLn(String);                        // string[]
 *   const vec = readLn(Number);                            // number[]
 *   const set = readLn(String, (a) => new Set(a));         // Set<string>
 *
 * `parser` is always required — there is no default cast.
 */
export function readLn<T>(parser: (token: string) => T): T[];
export function readLn<T, C>(
  parser: (token: string) => T,
  container: (values: T[]) => C,
): C;
export function readLn<T, C>(
  parser: (token: string) => T,
  container?: (values: T[]) => C,
): T[] | C {
  const line = nextLine();
  const tokens = line.length === 0 ? [] : line.split(/\s+/).filter(Boolean);
  const values = tokens.map((token) => applyParser(parser, token));
  return container ? container(values) : values;
}
