/**
 * The text print and println write for a number: the shortest decimal text
 * that reads back as the same value, with no exponent.
 *
 * String(value) already holds the shortest digits. It turns to an exponent
 * from 1e21 up and under 1e-6 ("1e+21", "1.5e-7"), and there the digits are
 * kept and the point is moved, zeros filling the gap either way: past 2^53
 * a number is padded with zeros. Negative zero is "-0", which String writes
 * as "0", another value. NaN and the infinities keep their names.
 *
 * See docs/modules/io-output.md.
 */
export function numberText(value: number): string {
  if (Object.is(value, -0)) return '-0';

  const shortest = String(value);
  const e = shortest.indexOf('e');
  if (e < 0) return shortest;

  const sign = shortest.startsWith('-') ? '-' : '';
  const [whole, fraction = ''] = shortest.slice(sign.length, e).split('.');
  const digits = whole + fraction;

  // Where the point stands among the digits: before the first one when it
  // is zero or less, past the last one when it is their count or more.
  const position = whole.length + Number(shortest.slice(e + 1));
  if (position <= 0) return `${sign}0.${'0'.repeat(-position)}${digits}`;
  if (position >= digits.length) {
    return sign + digits + '0'.repeat(position - digits.length);
  }
  return `${sign}${digits.slice(0, position)}.${digits.slice(position)}`;
}

/**
 * What print and println are to write for one element: the text of a
 * number, any other element as it is.
 */
export function respelled<T>(value: T): T | string {
  return typeof value === 'number' ? numberText(value) : value;
}
