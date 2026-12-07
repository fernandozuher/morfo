import { respelled } from './number_text.ts';

/**
 * Prints every element of values on one line, joined by sep.
 *
 * A number is written as the shortest decimal text that reads back as the
 * same value, with no exponent: 1e21 is "1000000000000000000000" and -0 is
 * "-0". Every other element is left to Array.prototype.join.
 *
 *   print([1, 2, 3]);            // "1 2 3"
 *   print([1, 2, 3], ', ');      // "1, 2, 3"
 */
export function print<T>(values: T[], sep: string = ' '): void {
  // A typed array, which a JavaScript caller may hand over: its own map
  // would turn each text back into a number.
  const texts = ArrayBuffer.isView(values)
    ? Array.from(values, respelled)
    : values.map(respelled);
  console.log(texts.join(sep));
}
