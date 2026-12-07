// What the signatures promise, checked by `tsc --noEmit` (npm test runs it first).
// `Is<A, B>` holds only when the two types are the same, and each line marked as
// an expected error breaks the compile the day it starts to be accepted. The body
// never runs: it would read stdin.
import test from 'node:test';
import assert from 'node:assert/strict';
import {
  bitWidth,
  binarySearch,
  choice,
  chunk,
  chunkBy,
  combinations,
  count,
  countIf,
  countSubstring,
  counter,
  dropWhile,
  gcd,
  getOr,
  idiv,
  isSorted,
  largest,
  lcm,
  lowerBound,
  max,
  maxBy,
  merge,
  min,
  minBy,
  minMax,
  modPow,
  nextPermutation,
  nthElement,
  orIfFalsy,
  orIfNullish,
  partition,
  permutations,
  popcount,
  prevPermutation,
  print,
  println,
  randomInt,
  read,
  readLn,
  reduceMany,
  reverse,
  rotate,
  sample,
  search,
  shuffle,
  skipInput,
  skipInputLn,
  smallest,
  sort,
  splitN,
  sum,
  takeWhile,
  trailingZeros,
  transform,
  uniqueBy,
  upperBound,
  windows,
  withCharAt,
  zipLongest,
} from '../src/index.ts';

type Is<A, B> =
  (<X>() => X extends A ? 1 : 2) extends <X>() => X extends B ? 1 : 2
    ? true
    : false;
const isType = <T extends true>(): T | undefined => undefined;

declare const generator: Generator<number>;
declare const fixed: readonly number[];
declare const numbers: number[];
declare const set: Set<number>;

export function compiledOnly(): void {
  // read: one value, tuples of 2 to 8, n values, a container.
  const r1 = read(Number);
  isType<Is<typeof r1, number>>();
  const r2 = read(String);
  isType<Is<typeof r2, string>>();
  const r3 = read(String, Number);
  isType<Is<typeof r3, [string, number]>>();
  const [text, value] = read(String, Number);
  isType<Is<typeof text, string>>();
  isType<Is<typeof value, number>>();
  const r4 = read(
    Number,
    Number,
    Number,
    Number,
    Number,
    Number,
    Number,
    String,
  );
  isType<
    Is<
      typeof r4,
      [number, number, number, number, number, number, number, string]
    >
  >();
  const r5 = read(3, Number);
  isType<Is<typeof r5, number[]>>();
  const r6 = read(3, String, (a) => new Set(a));
  isType<Is<typeof r6, Set<string>>>();
  const r7 = read(BigInt, String);
  isType<Is<typeof r7, [bigint, string]>>();
  // @ts-expect-error the parser is required
  read();
  // @ts-expect-error the parser is required after a count
  read(3);
  const r8 = read(
    Number,
    Number,
    Number,
    Number,
    Number,
    Number,
    Number,
    Number,
    (token) => token.length > 1,
  );
  isType<
    Is<
      typeof r8,
      [number, number, number, number, number, number, number, number, boolean]
    >
  >();
  // @ts-expect-error a count is not a parser
  read(Number, 3);

  // readLn
  const l1 = readLn(Number);
  isType<Is<typeof l1, number[]>>();
  const l2 = readLn(String, (a) => new Set(a));
  isType<Is<typeof l2, Set<string>>>();
  // @ts-expect-error the parser is required
  readLn();

  // skipInput, skipInputLn
  const s1 = skipInput();
  isType<Is<typeof s1, void>>();
  skipInput(3);
  skipInputLn();
  // @ts-expect-error a count is a number
  skipInput('3');

  // print takes an array; println any iterable
  print([1, 2]);
  print(['a'], ', ');
  // @ts-expect-error print stays narrower than println
  print(set);
  // @ts-expect-error print needs an array
  print(generator);
  println([1]);
  println(set);
  println(generator);
  println([1].values().map((v) => v + 1));

  // reduceMany: 2 to 8 folds, each with its own accumulator type
  const f2 = reduceMany(
    [1],
    (a: number, v) => a + v,
    0,
    (a: string, v) => a + v,
    '',
  );
  isType<Is<typeof f2, [number, string]>>();
  const add = (a: number, v: number) => a + v;
  const f8 = reduceMany(
    [1],
    add,
    0,
    add,
    0,
    add,
    0,
    add,
    0,
    add,
    0,
    add,
    0,
    add,
    0,
    (a: boolean) => a,
    false,
  );
  isType<
    Is<
      typeof f8,
      [number, number, number, number, number, number, number, boolean]
    >
  >();
  // @ts-expect-error one fold is below the arity TypeScript offers
  reduceMany([1], add, 0);
  // prettier-ignore
  // @ts-expect-error nine folds are above it
  reduceMany([1], add, 0, add, 0, add, 0, add, 0, add, 0, add, 0, add, 0, add, 0, add, 0);
  // @ts-expect-error the operation's accumulator must match its seed
  reduceMany([1], add, 'x', add, 0);

  // zipLongest with and without a fill
  const z1 = zipLongest([1], [2], 0);
  isType<Is<typeof z1, [number, number][]>>();
  const z2 = zipLongest([1], [2]);
  isType<Is<typeof z2, [number | undefined, number | undefined][]>>();
  const z3 = zipLongest(set, generator, 0);
  isType<Is<typeof z3, [number, number][]>>();
  // @ts-expect-error one T for both sides
  zipLongest([1], ['a'], 0);
  // @ts-expect-error one T for the fill
  zipLongest([1], [2], 'x');

  // orIfNullish and orIfFalsy: the union of the arguments
  const n1 = orIfNullish(null, 0, 'x');
  isType<Is<typeof n1, string | number | null>>();
  const n2 = orIfNullish(undefined, 'x');
  isType<Is<typeof n2, string | undefined>>();
  const o1 = orIfFalsy(0, 'x', true);
  isType<Is<typeof o1, string | number | boolean>>();

  // Scalars and folds
  const m1 = sum(numbers);
  isType<Is<typeof m1, number>>();
  const m2 = max(set);
  isType<Is<typeof m2, number>>();
  const m3 = min(generator);
  isType<Is<typeof m3, number>>();
  const m4 = maxBy(['a'], (s) => s.length);
  isType<Is<typeof m4, string>>();
  const m5 = minBy(['a'], (s) => s.length);
  isType<Is<typeof m5, string>>();
  const m6 = minMax(['a']);
  isType<Is<typeof m6, [string, string]>>();
  // What `<` orders: a primitive, or an object whose valueOf() answers one.
  const m7 = minMax([new Date(0), new Date(1)]);
  isType<Is<typeof m7, [Date, Date]>>();
  // @ts-expect-error a plain object has no order
  minMax([{ a: 1 }, { a: 0 }]);
  // @ts-expect-error nor has one for merge
  merge([{ a: 1 }], [{ a: 0 }]);
  // @ts-expect-error nor for a bound
  lowerBound([{ a: 1 }], { a: 0 });
  // @ts-expect-error nor as a key
  maxBy(['a'], (s) => ({ length: s.length }));
  // With a comparator isSorted orders anything.
  isSorted([{ a: 1 }], (x, y) => x.a - y.a);
  // @ts-expect-error and without one it does not
  isSorted([{ a: 1 }]);
  isType<Is<ReturnType<typeof gcd>, number>>();
  isType<Is<ReturnType<typeof lcm>, number>>();
  isType<Is<ReturnType<typeof idiv>, number>>();
  isType<Is<ReturnType<typeof popcount>, number>>();
  isType<Is<ReturnType<typeof trailingZeros>, number>>();
  isType<Is<ReturnType<typeof bitWidth>, number>>();
  // @ts-expect-error max is over numbers
  max(['a']);
  // @ts-expect-error sum is over numbers
  sum(['a']);

  // modPow: all numbers or all bigints
  const p1 = modPow(2, 3, 5);
  isType<Is<typeof p1, number>>();
  const p2 = modPow(2n, 3n, 5n);
  isType<Is<typeof p2, bigint>>();
  // @ts-expect-error the two types do not mix
  modPow(2n, 3, 5);
  // @ts-expect-error the two types do not mix
  modPow(2, 3n, 5);
  // @ts-expect-error the two types do not mix
  modPow(2, 3, 5n);

  // randomInt: one or two bounds
  const q1 = randomInt(5);
  isType<Is<typeof q1, number>>();
  const q2 = randomInt(1, 5);
  isType<Is<typeof q2, number>>();
  // @ts-expect-error a bound is required
  randomInt();
  // @ts-expect-error at most two bounds
  randomInt(1, 2, 3);

  // Collections over any iterable
  isType<Is<ReturnType<typeof count<number>>, number>>();
  count(set, 1);
  // @ts-expect-error the target is an element
  count([1], 'a');
  countIf(generator, (v) => v > 0);
  const c1 = counter(['a']);
  isType<Is<typeof c1, Map<string, number>>>();
  isSorted(set);
  isSorted(set, (a, b) => b - a);
  const g1 = takeWhile(set, (v) => v > 0);
  isType<Is<typeof g1, Generator<number>>>();
  const g2 = dropWhile(generator, (v) => v > 0);
  isType<Is<typeof g2, Generator<number>>>();
  const g3 = chunkBy(set, (a, b) => a === b);
  isType<Is<typeof g3, Generator<number[]>>>();
  const g4 = partition(set, (v) => v > 0);
  isType<Is<typeof g4, [number[], number[]]>>();
  const g5 = merge(set, generator);
  isType<Is<typeof g5, number[]>>();
  const g6 = smallest(set, 1);
  isType<Is<typeof g6, number[]>>();
  const g7 = largest(generator, 1);
  isType<Is<typeof g7, number[]>>();

  // In place: a mutable array, the same array back
  const t1 = sort([1]);
  isType<Is<typeof t1, number[]>>();
  const t2 = transform([1], (v) => v);
  isType<Is<typeof t2, number[]>>();
  const t3 = rotate(['a'], 1);
  isType<Is<typeof t3, string[]>>();
  const t4 = shuffle(['a']);
  isType<Is<typeof t4, string[]>>();
  const t5 = uniqueBy(['a'], (s) => s.length);
  isType<Is<typeof t5, string[]>>();
  const t6 = nthElement(['a'], 0);
  isType<Is<typeof t6, string>>();
  isType<Is<ReturnType<typeof nextPermutation>, boolean>>();
  isType<Is<ReturnType<typeof prevPermutation>, boolean>>();
  // @ts-expect-error sort is over numbers
  sort(['a']);
  // @ts-expect-error a readonly array cannot be rotated in place
  rotate(fixed, 1);
  // @ts-expect-error nor shuffled
  shuffle(fixed);
  // @ts-expect-error nor transformed
  transform(fixed, (v) => v);
  // @ts-expect-error nor compacted
  uniqueBy(fixed, (v) => v);
  // @ts-expect-error nor selected into
  nthElement(fixed, 0);
  // @ts-expect-error nor stepped
  nextPermutation(fixed);
  // @ts-expect-error nor stepped back
  prevPermutation(fixed);
  // @ts-expect-error the element type does not change: this is not map
  transform([1], (v) => String(v));

  // Random access: an array, readonly allowed, a generator refused
  const a1 = chunk(fixed, 2);
  isType<Is<typeof a1, Generator<number[]>>>();
  const a2 = windows(fixed, 2);
  isType<Is<typeof a2, Generator<number[]>>>();
  const a3 = combinations(fixed, 2);
  isType<Is<typeof a3, Generator<number[]>>>();
  const a4 = permutations(fixed);
  isType<Is<typeof a4, Generator<number[]>>>();
  permutations(fixed, 2);
  const a5 = sample(fixed, 1);
  isType<Is<typeof a5, number[]>>();
  const a6 = choice(fixed);
  isType<Is<typeof a6, number>>();
  isType<Is<ReturnType<typeof lowerBound<number>>, number>>();
  isType<Is<ReturnType<typeof upperBound<number>>, number>>();
  isType<Is<ReturnType<typeof binarySearch<number>>, boolean>>();
  isType<Is<ReturnType<typeof search<number>>, number>>();
  lowerBound(fixed, 1);
  upperBound(fixed, 1);
  binarySearch(fixed, 1);
  search(fixed, fixed);
  // @ts-expect-error chunk slices, so it needs an array
  chunk(generator, 2);
  // @ts-expect-error windows too
  windows(generator, 2);
  // @ts-expect-error combinations index
  combinations(generator, 2);
  // @ts-expect-error permutations index
  permutations(generator, 2);
  // @ts-expect-error sample indexes
  sample(generator, 1);
  // @ts-expect-error choice indexes
  choice(generator);
  // @ts-expect-error the bounds need random access
  lowerBound(generator, 1);
  // @ts-expect-error search indexes
  search(generator, [1]);

  // getOr: a read-only view of a map
  const v1 = getOr(new Map([['a', 1]]) as ReadonlyMap<string, number>, 'a', 0);
  isType<Is<typeof v1, number>>();
  // @ts-expect-error the fallback is a value of the map
  getOr(new Map([['a', 1]]), 'a', 'x');
  // @ts-expect-error the key is a key of the map
  getOr(new Map([['a', 1]]), 1, 0);

  // Strings
  isType<Is<ReturnType<typeof countSubstring>, number>>();
  isType<Is<ReturnType<typeof reverse>, string>>();
  isType<Is<ReturnType<typeof withCharAt>, string>>();
  isType<Is<ReturnType<typeof splitN>, string[]>>();
}

test('the signatures hold, or this file would not have compiled', () => {
  assert.equal(typeof compiledOnly, 'function');
});
