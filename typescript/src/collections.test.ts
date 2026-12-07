import assert from 'node:assert/strict';
import { test } from 'node:test';

import { isSorted } from './is_sorted.ts';
import { transform } from './transform.ts';
import { partition } from './partition.ts';
import { takeWhile } from './take_while.ts';
import { dropWhile } from './drop_while.ts';
import { rotate } from './rotate.ts';
import { chunk } from './chunk.ts';
import { windows } from './windows.ts';
import { uniqueBy } from './unique_by.ts';
import { shuffle } from './shuffle.ts';
import { sample } from './sample.ts';
import { getOr } from './get_or.ts';
import { nthElement, introselect } from './nth_element.ts';
import { merge } from './merge.ts';
import { smallest } from './smallest.ts';
import { largest } from './largest.ts';
import { chunkBy } from './chunk_by.ts';
import { zipLongest } from './zip_longest.ts';
import { choice } from './choice.ts';

function* naturals(): Generator<number> {
  for (let i = 0; ; i++) {
    yield i;
  }
}

function* iterate<T>(values: readonly T[]): Generator<T> {
  yield* values;
}

// --- isSorted ---------------------------------------------------------

test('isSorted is non-strict and true on the trivial cases', () => {
  assert.equal(isSorted([]), true);
  assert.equal(isSorted([1]), true);
  assert.equal(isSorted([1, 2, 2, 3]), true);
});

test('isSorted reports a pair out of order', () => {
  assert.equal(isSorted([2, 1]), false);
  assert.equal(isSorted([1, 2, 3, 2]), false);
});

test('isSorted says a sequence with NaN in it is not sorted', () => {
  assert.equal(isSorted([1, NaN, 3]), false);
  assert.equal(isSorted([NaN]), true);
});

test('isSorted reads a generator once and exits early', () => {
  let read = 0;
  function* counted(): Generator<number> {
    for (const v of [1, 5, 2, 9]) {
      read++;
      yield v;
    }
  }
  assert.equal(isSorted(counted()), false);
  assert.equal(read, 3);
});

// --- transform --------------------------------------------------------

test('transform rewrites in place and hands back the same array', () => {
  const values = [1, 2, 3];
  const result = transform(values, (v) => v * 2);
  assert.deepEqual(values, [2, 4, 6]);
  assert.equal(result, values);
});

test('transform leaves an empty array alone', () => {
  const values: number[] = [];
  assert.equal(
    transform(values, (v) => v + 1),
    values,
  );
  assert.deepEqual(values, []);
});

test('transform runs front to back', () => {
  const seen: number[] = [];
  transform([1, 2, 3], (v) => {
    seen.push(v);
    return v;
  });
  assert.deepEqual(seen, [1, 2, 3]);
});

// --- partition --------------------------------------------------------

test('partition is stable in both groups', () => {
  const [kept, rest] = partition([1, 2, 3, 4, 5, 6], (v) => v % 2 === 0);
  assert.deepEqual(kept, [2, 4, 6]);
  assert.deepEqual(rest, [1, 3, 5]);
});

test('partition calls the predicate once per element, in one pass', () => {
  let calls = 0;
  partition([1, 2, 3], (v) => {
    calls++;
    return v > 1;
  });
  assert.equal(calls, 3);
});

test('partition reads a generator and answers two empty groups for none', () => {
  const [kept, rest] = partition(iterate([1, 2, 3]), (v) => v > 2);
  assert.deepEqual(kept, [3]);
  assert.deepEqual(rest, [1, 2]);
  assert.deepEqual(
    partition([], () => true),
    [[], []],
  );
});

// --- takeWhile / dropWhile -------------------------------------------

test('takeWhile is lazy enough for an infinite source', () => {
  assert.deepEqual([...takeWhile(naturals(), (n) => n < 5)], [0, 1, 2, 3, 4]);
});

test('takeWhile stops asking after the first failure', () => {
  let calls = 0;
  const taken = [
    ...takeWhile([1, 2, 9, 3], (v) => {
      calls++;
      return v < 5;
    }),
  ];
  assert.deepEqual(taken, [1, 2]);
  assert.equal(calls, 3);
});

test('dropWhile keeps the element that failed', () => {
  assert.deepEqual([...dropWhile([1, 2, 9, 3], (v) => v < 5)], [9, 3]);
  assert.deepEqual([...dropWhile([1, 2], (v) => v < 5)], []);
  assert.deepEqual([...dropWhile([], () => true)], []);
});

test('dropWhile stops asking after the first failure', () => {
  let calls = 0;
  const rest = [
    ...dropWhile([1, 2, 9, 3, 4], (v) => {
      calls++;
      return v < 5;
    }),
  ];
  assert.deepEqual(rest, [9, 3, 4]);
  assert.equal(calls, 3);
});

test('takeWhile and dropWhile cover the input between them', () => {
  const values = [1, 2, 3, 4, 1];
  const pred = (v: number) => v < 3;
  assert.deepEqual(
    [...takeWhile(values, pred), ...dropWhile(values, pred)],
    values,
  );
});

// --- rotate -----------------------------------------------------------

test('a positive k rotates left, in place', () => {
  const values = [1, 2, 3, 4];
  assert.equal(rotate(values, 1), values);
  assert.deepEqual(values, [2, 3, 4, 1]);
});

test('a negative k rotates the other way', () => {
  assert.deepEqual(rotate([1, 2, 3, 4], -1), [4, 1, 2, 3]);
  assert.deepEqual(rotate([1, 2, 3, 4], -5), [4, 1, 2, 3]);
});

test('k is taken modulo the length', () => {
  assert.deepEqual(rotate([1, 2, 3, 4], 6), [3, 4, 1, 2]);
  assert.deepEqual(rotate([1, 2, 3, 4], 4), [1, 2, 3, 4]);
  assert.deepEqual(rotate([1, 2, 3, 4], 0), [1, 2, 3, 4]);
});

test('rotate leaves an empty array alone and refuses a fractional k', () => {
  assert.deepEqual(rotate([], 3), []);
  assert.throws(() => rotate([1, 2], 0.5), RangeError);
});

// --- chunk / windows --------------------------------------------------

test('chunk cuts blocks that do not overlap, the last one short', () => {
  assert.deepEqual(
    [...chunk([1, 2, 3, 4, 5, 6, 7], 3)],
    [[1, 2, 3], [4, 5, 6], [7]],
  );
  assert.deepEqual([...chunk([1, 2], 5)], [[1, 2]]);
  assert.deepEqual([...chunk([], 2)], []);
});

test('chunk rejects n < 1 when it is called, not when it is iterated', () => {
  assert.throws(() => chunk([1, 2], 0), RangeError);
  assert.throws(() => chunk([1, 2], -1), RangeError);
  assert.throws(() => chunk([1, 2], 1.5), RangeError);
});

test('windows slides by one and yields len - n + 1 of them', () => {
  assert.deepEqual(
    [...windows([1, 2, 3, 4], 2)],
    [
      [1, 2],
      [2, 3],
      [3, 4],
    ],
  );
  assert.equal([...windows([1, 2, 3, 4], 3)].length, 2);
  assert.deepEqual([...windows([1, 2], 5)], []);
  assert.deepEqual([...windows([], 1)], []);
});

test('windows rejects n < 1 when it is called', () => {
  assert.throws(() => windows([1, 2], 0), RangeError);
  assert.throws(() => windows([1, 2], 2.5), RangeError);
});

test('each block and window is a fresh array', () => {
  const blocks = [...chunk([1, 2, 3, 4], 2)];
  blocks[0][0] = 99;
  assert.deepEqual(blocks[1], [3, 4]);

  const runs = [...windows([1, 2, 3], 2)];
  runs[0][1] = 99;
  assert.deepEqual(runs[1], [2, 3]);
});

// --- uniqueBy ---------------------------------------------------------

test('uniqueBy folds NaN keys, as count() and Map do', () => {
  assert.deepEqual(
    uniqueBy([NaN, NaN, 1], (v) => v),
    [NaN, 1],
  );
  assert.deepEqual(
    uniqueBy([0, -0, 1], (v) => v),
    [0, 1],
  );
});

test('uniqueBy keeps the first of each adjacent run, in place', () => {
  const values = [1.1, 1.9, 2.2, 3.7, 3.1];
  const result = uniqueBy(values, (v) => Math.trunc(v));
  assert.equal(result, values);
  assert.deepEqual(values, [1.1, 2.2, 3.7]);
});

test('uniqueBy is adjacent, not distinct', () => {
  assert.deepEqual(
    uniqueBy([1, 1, 2, 1], (v) => v),
    [1, 2, 1],
  );
});

test('uniqueBy calls the key once per element', () => {
  let calls = 0;
  uniqueBy([1, 1, 2], (v) => {
    calls++;
    return v;
  });
  assert.equal(calls, 3);
});

test('uniqueBy leaves the trivial cases alone', () => {
  assert.deepEqual(
    uniqueBy([], (v) => v),
    [],
  );
  assert.deepEqual(
    uniqueBy([7], (v) => v),
    [7],
  );
});

// --- shuffle ----------------------------------------------------------

test('shuffle keeps the same elements, in the same array', () => {
  const values = Array.from({ length: 50 }, (_, i) => i);
  const result = shuffle(values);
  assert.equal(result, values);
  assert.deepEqual(
    [...values].sort((a, b) => a - b),
    Array.from({ length: 50 }, (_, i) => i),
  );
});

test('shuffle is unbiased over the six orders of three elements', () => {
  const seen = new Map<string, number>();
  const trials = 60_000;
  for (let i = 0; i < trials; i++) {
    const key = shuffle([1, 2, 3]).join('');
    seen.set(key, (seen.get(key) ?? 0) + 1);
  }
  assert.equal(seen.size, 6);
  for (const count of seen.values()) {
    // Expected 10000 with sd ~91; this band is over 20 sd wide.
    assert.ok(count > 8000 && count < 12000, `order seen ${count} times`);
  }
});

test('shuffle handles the trivial lengths', () => {
  assert.deepEqual(shuffle([]), []);
  assert.deepEqual(shuffle([7]), [7]);
});

// --- sample -----------------------------------------------------------

test('sample never reorders the input', () => {
  const values = [1, 2, 3, 4, 5];
  const before = [...values];
  sample(values, 3);
  assert.deepEqual(values, before);
});

test('sample draws without replacement', () => {
  const values = Array.from({ length: 30 }, (_, i) => i);
  for (let i = 0; i < 200; i++) {
    const drawn = sample(values, 10);
    assert.equal(drawn.length, 10);
    assert.equal(new Set(drawn).size, 10);
    for (const v of drawn) {
      assert.ok(values.includes(v));
    }
  }
});

test('sample with k === n is a permutation of the input', () => {
  const drawn = sample([1, 2, 3, 4], 4);
  assert.deepEqual(
    [...drawn].sort((a, b) => a - b),
    [1, 2, 3, 4],
  );
});

test('sample gives every element the same chance', () => {
  const seen = new Map<number, number>();
  const trials = 60_000;
  for (let i = 0; i < trials; i++) {
    const [drawn] = sample([1, 2, 3], 1);
    seen.set(drawn, (seen.get(drawn) ?? 0) + 1);
  }
  assert.equal(seen.size, 3);
  for (const count of seen.values()) {
    // Expected 20000 with sd ~115; this band is over 20 sd wide.
    assert.ok(count > 17000 && count < 23000, `element drawn ${count} times`);
  }
});

test('sample refuses a k out of range and allows k === 0', () => {
  assert.deepEqual(sample([1, 2, 3], 0), []);
  assert.throws(() => sample([1, 2, 3], -1), RangeError);
  assert.throws(() => sample([1, 2, 3], 4), RangeError);
  assert.throws(() => sample([1, 2, 3], 1.5), RangeError);
});

// --- getOr ------------------------------------------------------------

class CountingMap<K, V> extends Map<K, V> {
  gets = 0;
  probes = 0;

  override get(key: K): V | undefined {
    this.gets++;
    return super.get(key);
  }

  override has(key: K): boolean {
    this.probes++;
    return super.has(key);
  }
}

test('getOr hands back a stored falsy value', () => {
  const map = new Map<string, number | string | null>([
    ['zero', 0],
    ['empty', ''],
    ['nothing', null],
  ]);
  assert.equal(getOr(map, 'zero', 7), 0);
  assert.equal(getOr(map, 'empty', 'fallback'), '');
  assert.equal(getOr(map, 'nothing', 7), null);
});

test('getOr hands back the fallback for a missing key', () => {
  const map = new Map<string, number>([['a', 1]]);
  assert.equal(getOr(map, 'b', 7), 7);
  assert.equal(map.size, 1);
  assert.equal(map.has('b'), false);
});

test('getOr tells a stored undefined from a missing key', () => {
  const map = new Map<string, number | undefined>([['a', undefined]]);
  assert.equal(getOr(map, 'a', 7), undefined);
  assert.equal(getOr(map, 'b', 7), 7);
});

test('getOr probes once for a key that is present', () => {
  const map = new CountingMap<string, number>([['a', 1]]);
  assert.equal(getOr(map, 'a', 7), 1);
  assert.equal(map.gets, 1);
  assert.equal(map.probes, 0);
});

// --- nthElement --------------------------------------------------------

const ascending = <T>(a: T, b: T): number => (a < b ? -1 : a > b ? 1 : 0);

function checkSelected<T>(
  values: T[],
  k: number,
  original: readonly T[],
): void {
  const sorted = [...original].sort(ascending);
  assert.equal(values[k], sorted[k]);
  for (let i = 0; i < k; i++) assert.ok(!(values[k] < values[i]));
  for (let i = k + 1; i < values.length; i++)
    assert.ok(!(values[i] < values[k]));
  assert.deepEqual([...values].sort(ascending), sorted, 'a permutation');
}

test('nthElement returns the k-th smallest and places it', () => {
  const values = [7, 2, 9, 4, 1];
  assert.equal(nthElement(values, 2), 4);
  assert.equal(values[2], 4);
  checkSelected(values, 2, [7, 2, 9, 4, 1]);
});

test('numbers are ordered as numbers, never as strings', () => {
  const values = [10, 9, 1, 100, 25];
  assert.equal(nthElement(values, 1), 9);
  assert.equal(nthElement([10, 9, 1, 100, 25], 4), 100);
});

test('the ends and a single element', () => {
  assert.equal(nthElement([5, 3, 8], 0), 3);
  assert.equal(nthElement([5, 3, 8], 2), 8);
  assert.equal(nthElement([42], 0), 42);
});

test('k out of range, or not an integer, is a RangeError', () => {
  assert.throws(() => nthElement([], 0), RangeError);
  assert.throws(() => nthElement([1, 2], 2), RangeError);
  assert.throws(() => nthElement([1, 2], -1), RangeError);
  assert.throws(() => nthElement([1, 2], 0.5), RangeError);
  assert.throws(() => nthElement([1, 2], NaN), RangeError);
});

test('strings follow <', () => {
  assert.equal(nthElement(['pear', 'fig', 'apple', 'kiwi'], 1), 'fig');
});

test('nthElement agrees with a sorted copy over many random arrays', () => {
  for (let t = 0; t < 2000; t++) {
    const n = 1 + Math.floor(Math.random() * 60);
    // Few distinct values on some, so the equal band is exercised.
    const spread = t % 3 === 0 ? 4 : 1000;
    const original = Array.from({ length: n }, () =>
      Math.floor(Math.random() * spread - spread / 2),
    );
    const k = Math.floor(Math.random() * n);
    const values = [...original];
    assert.equal(nthElement(values, k), [...original].sort(ascending)[k]);
    checkSelected(values, k, original);
  }
});

test('sorted, reversed, constant and organ-pipe inputs', () => {
  const n = 1001;
  const shapes = [
    Array.from({ length: n }, (_, i) => i),
    Array.from({ length: n }, (_, i) => n - i),
    Array.from({ length: n }, () => 7),
    Array.from({ length: n }, (_, i) => Math.min(i, n - i)),
  ];
  for (const original of shapes) {
    for (const k of [0, 1, n >> 1, n - 2, n - 1]) {
      const values = [...original];
      nthElement(values, k);
      checkSelected(values, k, original);
    }
  }
});

test('the heapsort fallback selects correctly once the depth runs out', () => {
  for (let t = 0; t < 300; t++) {
    const n = 1 + Math.floor(Math.random() * 80);
    const original = Array.from({ length: n }, () =>
      Math.floor(Math.random() * 50),
    );
    const k = Math.floor(Math.random() * n);
    for (const depth of [0, 1, 2]) {
      const values = [...original];
      introselect(values, k, depth);
      checkSelected(values, k, original);
    }
  }
  // With no depth at all, the whole range is heapsorted.
  const values = [5, 3, 9, 1, 7, 3];
  introselect(values, 2, 0);
  assert.deepEqual(values, [1, 3, 3, 5, 7, 9]);
});

// --- isSorted with a comparator ---------------------------------------

test('with a comparator, isSorted asks the order that comparator sorts into', () => {
  const descending = (a: number, b: number): number => b - a;
  assert.equal(isSorted([3, 2, 1], descending), true);
  assert.equal(isSorted([3, 3, 1], descending), true);
  assert.equal(isSorted([1, 2, 3], descending), false);
  assert.equal(isSorted([], descending), true);
  assert.equal(isSorted([7], descending), true);
});

test('the comparator is handed (previous, value), and zero is sorted', () => {
  const seen: [number, number][] = [];
  const cmp = (a: number, b: number): number => {
    seen.push([a, b]);
    return 0;
  };
  assert.equal(isSorted([1, 2, 3], cmp), true);
  assert.deepEqual(seen, [
    [1, 2],
    [2, 3],
  ]);
});

test('a comparator answering NaN counts as zero, as sort() reads it', () => {
  assert.equal(
    isSorted([1, 2], () => NaN),
    true,
  );
});

test('the comparator orders what < cannot: objects by a field', () => {
  const byAge = (a: { age: number }, b: { age: number }): number =>
    a.age - b.age;
  assert.equal(isSorted([{ age: 3 }, { age: 5 }], byAge), true);
  assert.equal(isSorted([{ age: 5 }, { age: 3 }], byAge), false);
});

test('with a comparator, isSorted reads a generator once and exits early', () => {
  let read = 0;
  function* counted(): Generator<number> {
    for (const v of [9, 5, 7, 1]) {
      read++;
      yield v;
    }
  }
  assert.equal(
    isSorted(counted(), (a, b) => b - a),
    false,
  );
  assert.equal(read, 3);
});

test('isSorted with a comparator agrees with sorting a copy', () => {
  const cmp = (a: number, b: number): number => b - a;
  for (let round = 0; round < 500; round++) {
    const values = Array.from({ length: round % 7 }, () =>
      Math.floor(Math.random() * 4),
    );
    const sorted = [...values].sort(cmp);
    assert.equal(
      isSorted(values, cmp),
      values.every((v, i) => v === sorted[i]),
      `values = ${values}`,
    );
  }
});

// --- merge ------------------------------------------------------------

const byNumber = (x: number, y: number): number => x - y;

test('merge interleaves two sorted sequences into one', () => {
  assert.deepEqual(merge([1, 4, 6], [2, 3, 5]), [1, 2, 3, 4, 5, 6]);
  assert.deepEqual(merge([1, 10], [2, 9]), [1, 2, 9, 10]);
  assert.deepEqual(merge(['apple', 'pear'], ['fig']), ['apple', 'fig', 'pear']);
});

test('merge with an empty side gives the other one back', () => {
  assert.deepEqual(merge([], [1, 2]), [1, 2]);
  assert.deepEqual(merge([1, 2], []), [1, 2]);
  assert.deepEqual(merge<number>([], []), []);
});

test('merge is stable: of equal elements, the one from a comes first', () => {
  interface Item {
    v: number;
    from: string;
    valueOf(): number;
  }
  const item = (v: number, from: string): Item => ({
    v,
    from,
    valueOf: () => v,
  });
  const merged = merge(
    [item(1, 'a'), item(2, 'a'), item(2, 'a')],
    [item(2, 'b'), item(3, 'b')],
  );
  assert.deepEqual(
    merged.map((x) => `${x.v}${x.from}`),
    ['1a', '2a', '2a', '2b', '3b'],
  );
});

test('merge never modifies its inputs and reads any iterable', () => {
  const a = [1, 3];
  const b = [2];
  merge(a, b);
  assert.deepEqual(a, [1, 3]);
  assert.deepEqual(b, [2]);
  assert.deepEqual(merge(iterate([1, 3, 5]), new Set([2, 4])), [1, 2, 3, 4, 5]);
});

test('merge of unsorted input keeps every element and does not crash', () => {
  assert.deepEqual(merge([3, 1], [2, 0]).sort(byNumber), [0, 1, 2, 3]);
});

test('merge makes at most n + m - 1 comparisons', () => {
  let compared = 0;
  const item = (v: number): number =>
    ({
      valueOf: () => {
        compared++;
        return v;
      },
    }) as unknown as number;
  const a = Array.from({ length: 50 }, (_, i) => item(2 * i));
  const b = Array.from({ length: 50 }, (_, i) => item(2 * i + 1));
  merge(a, b);
  assert.ok(compared / 2 <= 99, `${compared / 2} comparisons`);
});

test('merge agrees with concatenate-and-sort over random sorted arrays', () => {
  for (let round = 0; round < 500; round++) {
    const a = Array.from({ length: round % 9 }, () =>
      Math.floor(Math.random() * 10),
    ).sort(byNumber);
    const b = Array.from({ length: (round * 7) % 11 }, () =>
      Math.floor(Math.random() * 10),
    ).sort(byNumber);
    assert.deepEqual(merge(a, b), [...a, ...b].sort(byNumber));
  }
});

// --- smallest / largest -----------------------------------------------

test('smallest is ascending and largest descending', () => {
  assert.deepEqual(smallest([7, 2, 9, 4, 1], 3), [1, 2, 4]);
  assert.deepEqual(largest([7, 2, 9, 4, 1], 3), [9, 7, 4]);
  assert.deepEqual(smallest([10, 9, 1, 100], 2), [1, 9]);
  assert.deepEqual(largest([10, 9, 1, 100], 2), [100, 10]);
});

test('a k at or past the length gives every element, sorted; 0 gives none', () => {
  assert.deepEqual(smallest([3, 1, 2], 10), [1, 2, 3]);
  assert.deepEqual(largest([3, 1, 2], 3), [3, 2, 1]);
  assert.deepEqual(smallest<number>([], 2), []);
  assert.deepEqual(smallest([3, 1, 2], 0), []);
  assert.deepEqual(largest([3, 1, 2], 0), []);
});

test('smallest and largest refuse a negative or fractional k', () => {
  for (const f of [smallest, largest]) {
    assert.throws(() => f([1, 2], -1), RangeError);
    assert.throws(() => f([1, 2], 1.5), RangeError);
  }
});

test('smallest and largest leave the input alone and read any iterable', () => {
  const values = [5, 1, 4, 2, 3];
  smallest(values, 2);
  largest(values, 2);
  assert.deepEqual(values, [5, 1, 4, 2, 3]);
  assert.deepEqual(smallest(iterate([5, 3, 4, 1, 2]), 2), [1, 2]);
  assert.deepEqual(largest(new Set([5, 3, 4]), 2), [5, 4]);
});

test('smallest and largest agree with a sorted copy', () => {
  for (let round = 0; round < 1000; round++) {
    const n = round % 23;
    const values = Array.from({ length: n }, () =>
      Math.floor(Math.random() * 12),
    );
    const k = Math.floor(Math.random() * (n + 3));
    const sorted = [...values].sort(byNumber);
    assert.deepEqual(smallest(values, k), sorted.slice(0, k));
    assert.deepEqual(largest(values, k), sorted.reverse().slice(0, k));
  }
});

// --- chunkBy ----------------------------------------------------------

test('chunkBy cuts the sequence into its runs', () => {
  const sameParity = (a: number, b: number): boolean => a % 2 === b % 2;
  assert.deepEqual(
    [...chunkBy([1, 1, 2, 3, 3], (a, b) => a === b)],
    [[1, 1], [2], [3, 3]],
  );
  assert.deepEqual(
    [...chunkBy([3, 1, 4, 1, 5, 9, 2, 6], sameParity)],
    [[3, 1], [4], [1, 5, 9], [2, 6]],
  );
  assert.deepEqual(
    [...chunkBy([1, 2, 5, 3, 4, 0], (a, b) => b > a)],
    [[1, 2, 5], [3, 4], [0]],
  );
});

test('chunkBy calls the predicate n - 1 times, once per pair, in order', () => {
  const seen: [number, number][] = [];
  [
    ...chunkBy([1, 2, 3, 4], (a, b) => {
      seen.push([a, b]);
      return true;
    }),
  ];
  assert.deepEqual(seen, [
    [1, 2],
    [2, 3],
    [3, 4],
  ]);
});

test('chunkBy on empty input yields nothing, and the last run is kept', () => {
  assert.deepEqual([...chunkBy<number>([], () => true)], []);
  assert.deepEqual(
    [...chunkBy([2, 4, 1], (a, b) => a % 2 === b % 2)],
    [[2, 4], [1]],
  );
});

test('chunkBy is lazy enough for an infinite source', () => {
  const runs = chunkBy(
    naturals(),
    (a, b) => Math.floor(a / 3) === Math.floor(b / 3),
  );
  assert.deepEqual(runs.next().value, [0, 1, 2]);
  assert.deepEqual(runs.next().value, [3, 4, 5]);
});

test('chunkBy agrees with a hand-written loop', () => {
  for (let round = 0; round < 500; round++) {
    const values = Array.from({ length: round % 13 }, () =>
      Math.floor(Math.random() * 3),
    );
    const expected: number[][] = [];
    for (const v of values) {
      const last = expected.at(-1);
      if (last && last.at(-1) === v) last.push(v);
      else expected.push([v]);
    }
    assert.deepEqual([...chunkBy(values, (a, b) => a === b)], expected);
  }
});

// --- zipLongest -------------------------------------------------------

test('zipLongest pairs until the longer side ends, filling the shorter', () => {
  assert.deepEqual(zipLongest([1, 2, 3], [4, 5], 0), [
    [1, 4],
    [2, 5],
    [3, 0],
  ]);
  assert.deepEqual(zipLongest([1], [4, 5], 0), [
    [1, 4],
    [0, 5],
  ]);
  assert.deepEqual(zipLongest<number>([], [], 0), []);
});

test('zipLongest without a fill fills with undefined', () => {
  const pairs: [number | undefined, number | undefined][] = zipLongest(
    [1, 2],
    [3],
  );
  assert.deepEqual(pairs, [
    [1, 3],
    [2, undefined],
  ]);
});

test('zipLongest keeps a real null in the data and reads any iterable', () => {
  assert.deepEqual(zipLongest<number | null>([null], [1, 2], 0), [
    [null, 1],
    [0, 2],
  ]);
  assert.deepEqual(zipLongest(iterate(['a']), new Set(['b', 'c']), '-'), [
    ['a', 'b'],
    ['-', 'c'],
  ]);
});

test('zipLongest agrees with an index loop', () => {
  for (let round = 0; round < 200; round++) {
    const a = Array.from({ length: round % 6 }, (_, i) => i);
    const b = Array.from({ length: (round * 5) % 7 }, (_, i) => 10 + i);
    const expected = Array.from(
      { length: Math.max(a.length, b.length) },
      (_, i) => [i < a.length ? a[i] : -1, i < b.length ? b[i] : -1],
    );
    assert.deepEqual(zipLongest(a, b, -1), expected);
  }
});

// --- choice -----------------------------------------------------------

test('choice returns an element, and a single one always', () => {
  const values = [3, 1, 2];
  for (let i = 0; i < 100; i++) {
    assert.ok(values.includes(choice(values)));
  }
  assert.equal(choice(['only']), 'only');
  assert.deepEqual(values, [3, 1, 2]);
});

test('choice is uniform over the positions', () => {
  const values = ['a', 'a', 'b', 'c'];
  const seen = new Map<string, number>();
  const draws = 40000;
  for (let i = 0; i < draws; i++) {
    const v = choice(values);
    seen.set(v, (seen.get(v) ?? 0) + 1);
  }
  assert.ok(Math.abs(seen.get('a')! / draws - 0.5) < 0.02);
  assert.ok(Math.abs(seen.get('b')! / draws - 0.25) < 0.02);
  assert.ok(Math.abs(seen.get('c')! / draws - 0.25) < 0.02);
});

test('choice refuses empty input', () => {
  assert.throws(() => choice([]), RangeError);
});
