import { nextToken } from './tokenizer.js';

/**
 * Reads and discards `n` whitespace-delimited tokens (default 1), for
 * input that must be consumed from stdin but isn't otherwise needed.
 *
 *   skipInput();     // discard one token
 *   skipInput(3);    // discard 3 tokens
 */
export function skipInput(n = 1) {
  for (let i = 0; i < n; i++) nextToken();
}
