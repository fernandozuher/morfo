import { nextLine } from './tokenizer.ts';

/**
 * Reads and discards a full line, for input that must be consumed from
 * stdin but isn't otherwise needed.
 */
export function skipInputLn(): void {
  nextLine();
}
