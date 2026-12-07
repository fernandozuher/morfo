import { format } from 'node:util';
import { respelled } from './number_text.ts';

// How much output accumulates before a write reaches stdout. console.log
// writes once per call, which is one write(2) syscall per line — 20 000 of
// them for a 20 000-line answer, against 27 for the same output through
// this buffer.
const BUFFER_SIZE = 1 << 16;

/**
 * Prints each element of values on its own line.
 *
 * Takes any iterable, not just an array, so a lazy pipeline reaches it
 * without being materialized first — matching sum(), max(), counter()
 * and countIf(), which all accept Iterable<T> too.
 *
 * Buffers and flushes before returning — within the call, so nothing
 * stays buffered past it and lands out of order with a later console.log.
 *
 * Formatting is util.format(value), which is what console.log(value)
 * itself uses for a single argument, so objects still print inspected
 * rather than as "[object Object]". A number is the exception: it is
 * written as print writes it, with no exponent.
 *
 *   println([1, 2, 3]);
 *   println(player.values().map((score) => score + 1));
 */
export function println<T>(values: Iterable<T>): void {
  let buffer = '';

  for (const value of values) {
    buffer += `${format(respelled(value))}\n`;
    if (buffer.length >= BUFFER_SIZE) {
      process.stdout.write(buffer);
      buffer = '';
    }
  }

  if (buffer.length > 0) process.stdout.write(buffer);
}
