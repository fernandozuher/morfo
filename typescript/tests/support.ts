// What the port's own tests count and run with: sources and arrays that tally
// their reads, elements that tally their comparisons, an input built to defeat a
// quickselect, a chi-squared check, and a real process with stdin on a pipe.
import assert from 'node:assert/strict';
import { spawnSync } from 'node:child_process';
import v8 from 'node:v8';
import vm from 'node:vm';

const INDEX = new URL('../src/index.ts', import.meta.url).href;
// Long enough for a loaded machine: a guard against a hang, not a time limit.
const TIMEOUT_MS = 120_000;

/** Lets a test call a function outside its signature. */
export const untyped = (f: unknown): any => f;

/** A generator over `items`: readable once. */
export function* once<T>(items: Iterable<T>): Generator<T> {
  yield* items;
}

/** 0, 1, 2, ... without end. */
export function* naturals(): Generator<number> {
  for (let i = 0; ; i++) yield i;
}

/** An iterable counting its traversals, its next() calls and its return() calls. */
export class Source<T> implements Iterable<T> {
  items: Iterable<T>;
  iterators = 0;
  nexts = 0;
  returns = 0;

  constructor(items: Iterable<T>) {
    this.items = items;
  }

  [Symbol.iterator](): Iterator<T> & Iterable<T> {
    this.iterators++;
    const inner = this.items[Symbol.iterator]();
    const next = (): IteratorResult<T> => {
      this.nexts++;
      return inner.next();
    };
    const close = (value?: unknown): IteratorResult<T> => {
      this.returns++;
      return { done: true, value };
    };
    return {
      next,
      return: close,
      [Symbol.iterator]() {
        return this;
      },
    };
  }
}

/** An array behind a Proxy that tallies reads and writes of its elements. */
export function tracked<T>(items: T[]): {
  values: T[];
  tally: { reads: number; writes: number };
} {
  const tally = { reads: 0, writes: 0 };
  const isIndex = (key: string | symbol) =>
    typeof key === 'string' && /^\d+$/.test(key);
  const values = new Proxy(items, {
    get(target, key, receiver) {
      if (isIndex(key)) tally.reads++;
      return Reflect.get(target, key, receiver) as unknown;
    },
    set(target, key, value, receiver) {
      if (isIndex(key)) tally.writes++;
      return Reflect.set(target, key, value, receiver);
    },
  });
  return { values, tally };
}

interface Counted {
  value: number;
  valueOf(): number;
}

/**
 * Objects ordering as `items` do, with every valueOf tallied: a `<` between two
 * of them is two valueOf calls, so `tally.comparisons()` is valueOf / 2.
 */
export function counted(items: number[]): {
  values: Counted[];
  tally: { valueOf: number; comparisons(): number };
} {
  const tally = {
    valueOf: 0,
    comparisons() {
      return this.valueOf / 2;
    },
  };
  const values = items.map((value) => ({
    value,
    valueOf() {
      tally.valueOf++;
      return value;
    },
  }));
  return { values, tally };
}

/**
 * McIlroy's "A Killer Adversary for Quicksort": answers comparisons so as to make
 * any pivot rule choose badly, fixing each value only when it must. The order so
 * far is consistent, so what the algorithm under test does is correct, only as
 * slow as it can be made to be. `a < b` reads a.valueOf() and then b.valueOf(), so
 * the first returns 0 and the second answers the comparison.
 */
export function adversary(n: number) {
  const state = {
    value: new Array<number>(n).fill(Infinity),
    comparisons: 0,
    left: -1,
    solid: 0,
    candidate: 0,
  };
  const compare = (x: number, y: number) => {
    state.comparisons++;
    const value = state.value;
    if (value[x] === Infinity && value[y] === Infinity) {
      if (x === state.candidate) value[x] = state.solid;
      else value[y] = state.solid;
      state.solid++;
    }
    if (value[x] === Infinity) state.candidate = x;
    else if (value[y] === Infinity) state.candidate = y;
    if (value[x] === value[y]) return 0;
    return value[x]! < value[y]! ? -1 : 1;
  };
  const elements = Array.from({ length: n }, (_, index) => ({
    index,
    valueOf() {
      if (state.left < 0) {
        state.left = index;
        return 0;
      }
      const x = state.left;
      state.left = -1;
      return compare(x, index) < 0 ? 1 : 0;
    },
  }));
  return { elements, state };
}

v8.setFlagsFromString('--expose-gc');
const collect = vm.runInNewContext('gc') as () => void;

/**
 * Bytes the heap grew between the middle and the end of a sequence of `n` items
 * read by `consume`, collected at both points: about nothing when each item is
 * dropped after its turn, and half of everything when the items are kept.
 */
export function heapGrowthWhileReading<T>(
  n: number,
  make: (i: number) => T,
  consume: (source: Generator<T>) => unknown,
): number {
  let atMiddle = 0;
  let atEnd = 0;
  function* source(): Generator<T> {
    for (let i = 0; i < n; i++) {
      if (i === n >> 1) {
        collect();
        atMiddle = process.memoryUsage().heapUsed;
      }
      if (i === n - 1) {
        collect();
        atEnd = process.memoryUsage().heapUsed;
      }
      yield make(i);
    }
  }
  consume(source());
  return atEnd - atMiddle;
}

/** A small seeded generator, so that a random case can be repeated. */
export function seeded(seed: number): () => number {
  let a = seed >>> 0;
  return () => {
    a = (a + 0x6d2b79f5) >>> 0;
    let t = a;
    t = Math.imul(t ^ (t >>> 15), t | 1);
    t ^= t + Math.imul(t ^ (t >>> 7), t | 61);
    return ((t ^ (t >>> 14)) >>> 0) / 2 ** 32;
  };
}

/** Pearson's statistic for the tallies in `observed` against a flat expectation. */
export function chiSquared(observed: number[]): number {
  const total = observed.reduce((a, b) => a + b, 0);
  const expected = total / observed.length;
  return observed.reduce((sum, o) => sum + (o - expected) ** 2 / expected, 0);
}

/**
 * Asserts the tallies are flat, at a threshold no fair generator reaches by
 * chance: Wilson-Hilferty's upper tail at z = 6.5, about 4 * 10^-11 per check.
 * Math.random() cannot be seeded, so a lower bar would fail some day by luck.
 */
export function assertUniform(observed: number[], label: string): void {
  const df = observed.length - 1;
  const term = 2 / (9 * df);
  const critical = df * (1 - term + 6.5 * Math.sqrt(term)) ** 3;
  const statistic = chiSquared(observed);
  assert.ok(
    statistic < critical,
    `${label}: chi-squared ${statistic} over ${critical} for ${JSON.stringify(observed)}`,
  );
}

/** Whether Object.prototype is as a fresh realm has it: nothing was added. */
export function assertNoPollution(): void {
  assert.deepEqual(Object.keys(Object.prototype), []);
  const fresh: Record<string, unknown> = {};
  for (const name of ['polluted', 'value', 'x', 'y', 'count']) {
    assert.equal(fresh[name], undefined);
  }
}

/**
 * Runs `program` in a process of its own: the readers keep one cursor over the
 * process's stdin, and the writers go to its stdout. `program` sees every morfo
 * export by name.
 */
export function run(program: string, stdin: string | Uint8Array = '') {
  const source = `import * as morfo from ${JSON.stringify(INDEX)};
const { ${EXPORTS.join(', ')} } = morfo;
${program}`;
  return spawnSync(
    process.execPath,
    ['--input-type=module', '--eval', source],
    {
      input: stdin,
      encoding: 'utf8',
      maxBuffer: 1 << 28,
      timeout: TIMEOUT_MS,
    },
  );
}

/** The stdout of a program that had to end cleanly. */
export function output(
  program: string,
  stdin: string | Uint8Array = '',
): string {
  const done = run(program, stdin);
  assert.equal(done.status, 0, done.error?.message ?? done.stderr);
  return done.stdout;
}

/** The whole name, kind and message of what `expression` throws in a process. */
export function thrownBy(expression: string, stdin = ''): string {
  const done = output(
    `try { console.log(JSON.stringify(${expression})); }
     catch (e) { console.log(e.constructor.name + ': ' + e.message); }`,
    stdin,
  );
  return done.trimEnd();
}

export const EXPORTS = [
  'print',
  'println',
  'read',
  'readLn',
  'skipInput',
  'skipInputLn',
  'count',
  'countIf',
  'counter',
  'reduceMany',
  'sort',
  'isSorted',
  'transform',
  'partition',
  'takeWhile',
  'dropWhile',
  'rotate',
  'chunk',
  'windows',
  'uniqueBy',
  'shuffle',
  'sample',
  'getOr',
  'nthElement',
  'merge',
  'smallest',
  'largest',
  'chunkBy',
  'zipLongest',
  'choice',
  'lowerBound',
  'upperBound',
  'binarySearch',
  'search',
  'combinations',
  'permutations',
  'nextPermutation',
  'prevPermutation',
  'sum',
  'max',
  'min',
  'maxBy',
  'minBy',
  'minMax',
  'gcd',
  'lcm',
  'idiv',
  'popcount',
  'trailingZeros',
  'modPow',
  'bitWidth',
  'randomInt',
  'countSubstring',
  'reverse',
  'withCharAt',
  'splitN',
  'orIfNullish',
  'orIfFalsy',
];

/** Every array of length up to `longest` over `alphabet`. */
export function* arraysOver<T>(alphabet: T[], longest: number): Generator<T[]> {
  yield [];
  let layer: T[][] = [[]];
  for (let length = 1; length <= longest; length++) {
    const next: T[][] = [];
    for (const prefix of layer) {
      for (const letter of alphabet) {
        const extended = [...prefix, letter];
        next.push(extended);
        yield extended;
      }
    }
    layer = next;
  }
}

export const numeric = (a: number, b: number): number =>
  a < b ? -1 : a > b ? 1 : 0;
