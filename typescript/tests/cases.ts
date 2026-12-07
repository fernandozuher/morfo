// Runs the shared case files of tests/shared/cases against a call; the format
// is in tests/shared/model.py.
import assert from 'node:assert/strict';
import { readFileSync } from 'node:fs';
import { dirname, join } from 'node:path';
import { fileURLToPath } from 'node:url';

const CASES = join(
  dirname(fileURLToPath(import.meta.url)),
  '..',
  '..',
  'tests',
  'shared',
  'cases',
);
const PORT = 'ts';

const number = (t: string): number =>
  t === 'nan'
    ? NaN
    : t === 'inf'
      ? Infinity
      : t === '-inf'
        ? -Infinity
        : Number(t);
const inside = (f: string): string => f.slice(1, -1);
const split = (f: string): string[] =>
  inside(f) === '' ? [] : inside(f).split(',');
const unescape = (s: string): string =>
  s.replace(/%([0-9A-F]{2})/g, (_, h: string) =>
    String.fromCharCode(parseInt(h, 16)),
  );

export class Row {
  fields: string[];
  constructor(fields: string[]) {
    this.fields = fields;
  }
  field(i: number) {
    return this.fields[3 + i];
  }
  integer(i: number) {
    return Number(this.field(i));
  }
  number(i: number) {
    return number(this.field(i));
  }
  ints(i: number) {
    return split(this.field(i)).map(Number);
  }
  floats(i: number) {
    return split(this.field(i)).map(number);
  }
  str(i: number) {
    return unescape(inside(this.field(i)));
  }
  strs(i: number) {
    return split(this.field(i)).map((s) => unescape(inside(s)));
  }
  nints(i: number) {
    return split(this.field(i)).map((s) => (s === 'null' ? null : Number(s)));
  }
}

export const even = (x: number): boolean => x % 2 === 0;
export const key3 = (x: number): number => Math.abs(x) % 3;
export const same = (a: number, b: number): boolean =>
  Math.abs(a) % 2 === Math.abs(b) % 2;
export const cmpDesc = (a: number, b: number): number => b - a;
export const mapOf = (keys: number[], values: number[]): Map<number, number> =>
  new Map(keys.map((k, i) => [k, values[i]]));

const escape = (s: string): string => {
  let out = '"';
  for (const ch of s) {
    const c = ch.codePointAt(0)!;
    out +=
      '%",[]{}:'.includes(ch) || c < 0x20 || c === 0x7f
        ? '%' + c.toString(16).toUpperCase().padStart(2, '0')
        : ch;
  }
  return out + '"';
};

export function render(v: any): string {
  if (v === null || v === undefined) return 'null';
  if (typeof v === 'boolean') return String(v);
  if (typeof v === 'number') {
    if (Number.isNaN(v)) return '~nan';
    if (!Number.isFinite(v)) return v > 0 ? '~inf' : '~-inf';
    if (Object.is(v, -0)) return '~-0.0';
    return String(v);
  }
  if (typeof v === 'bigint') return v.toString();
  if (typeof v === 'string') return escape(v);
  if (v instanceof Map) {
    const keys = [...v.keys()].sort((a, b) => a - b);
    return (
      '{' + keys.map((k) => render(k) + ':' + render(v.get(k))).join(',') + '}'
    );
  }
  if (Array.isArray(v)) return '[' + v.map(render).join(',') + ']';
  throw new TypeError(`no canonical text for ${v}`);
}

const tokens = (s: string): string[] =>
  s
    .replace(/^~/, '')
    .split(/[[\],]/)
    .filter((t) => t !== '');

function equalNumbers(a: string, b: string): boolean {
  const x = number(a);
  const y = number(b);
  if (Number.isNaN(x) || Number.isNaN(y))
    return Number.isNaN(x) && Number.isNaN(y);
  return Object.is(x, y);
}

function matches(actual: string, expected: string): boolean {
  if (!actual.includes('~') && !expected.includes('~'))
    return actual === expected;
  const a = tokens(actual);
  const b = tokens(expected);
  // An integer answer has no sign on its zero, so -0 passes for 0 unless a float is expected.
  const strict = expected.includes('~');
  return (
    a.length === b.length &&
    a.every((t, i) =>
      strict ? equalNumbers(t, b[i]) : number(t) === number(b[i]),
    )
  );
}

export function run(name: string, fn: (r: Row) => string): void {
  const failures: string[] = [];
  for (const line of readFileSync(join(CASES, `${name}.txt`), 'utf8').split(
    '\n',
  )) {
    if (line === '' || line.startsWith('#')) continue;
    const fields = line.split('\t');
    if (fields[1] !== '*' && !fields[1].split(',').includes(PORT)) continue;
    const expected = fields.at(-1)!;
    let actual: string;
    try {
      actual = fn(new Row(fields));
    } catch (e) {
      actual = expected === '!' ? '!' : `! ${e}`;
    }
    if (!matches(actual, expected)) {
      failures.push(
        `case ${fields[0]} concern "${fields[2]}": expected ${expected}, got ${actual}`,
      );
    }
  }
  assert.equal(failures.length, 0, failures.slice(0, 20).join('\n'));
}
