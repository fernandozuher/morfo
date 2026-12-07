import { nextToken } from './tokenizer.ts';

/**
 * Reads and discards `n` whitespace-delimited tokens (default 1), for
 * input that must be consumed from stdin but isn't otherwise needed.
 *
 *   skipInput();     // discard one token
 *   skipInput(3);    // discard 3 tokens
 */
export function skipInput(n: number = 1): void {
  for (let i = 0; i < n; i++) nextToken();
}
