// collections.md, what the shared table cannot reach: every iterable shape,
// generators consumed once, laziness, aliasing and the kind of each error.
import test from 'node:test';
import assert from 'node:assert/strict';
import {
  chunk,
  chunkBy,
  count,
  countIf,
  counter,
  dropWhile,
  getOr,
  isSorted,
  largest,
  merge,
  nthElement,
  partition,
  reduceMany,
  rotate,
  smallest,
  sort,
  takeWhile,
  transform,
  uniqueBy,
  windows,
  zipLongest,
} from '../src/index.ts';
import {
  arraysOver,
  naturals,
  numeric,
  once,
  seeded,
  Source,
  tracked,
  untyped,
} from './support.ts';

const add = (a: any, v: any) => a + v;

function randomIntegers(seed: any, length: any, range: any) {
  const next = seeded(seed);
  return Array.from({ length }, () => Math.floor(next() * range));
}

// count -------------------------------------------------------------------------

test('count: every iterable shape', () => {
  const values = [1, 2, 1, 3, 1];
  assert.equal(count(values, 1), 3);
  assert.equal(count(once(values), 1), 3);
  assert.equal(count(new Set(values), 1), 1);
  assert.equal(count(new Map(values.entries()).values(), 1), 3);
  assert.equal(count(new Int32Array(values), 1), 3);
  assert.equal(count('banana', 'a'), 3);
});

test('count: empty input counts 0', () => {
  assert.equal(count([], 1), 0);
  assert.equal(count(once([]), 1), 0);
  assert.equal(count(new Set(), 1), 0);
});

test('count: SameValueZero, not === and not Object.is', () => {
  assert.equal(count([NaN, 1, NaN], NaN), 2);
  assert.equal(count([0, -0], 0), 2);
  assert.equal(count([0, -0], -0), 2);
  assert.equal(count(untyped([1, '1']), 1), 1);
  assert.equal(count(untyped([null, undefined]), null), 1);
  assert.equal(count(untyped([null, undefined]), undefined), 1);
});

test('count: objects by identity', () => {
  const a = {};
  assert.equal(count([a, {}, a], a), 2);
});

test('count: agrees with a separate reference over every small array', () => {
  const alphabet = [0, -0, 1, NaN];
  const same = (x: any, y: any) => x === y || (x !== x && y !== y);
  for (const values of arraysOver(alphabet, 5)) {
    for (const target of alphabet) {
      assert.equal(
        count(values, target),
        values.filter((v) => same(v, target)).length,
      );
    }
  }
});

test('count: one traversal, to the end, leaving the input alone', () => {
  const source = new Source([1, 2, 3]);
  count(source, 2);
  assert.equal(source.iterators, 1);
  assert.equal(source.nexts, 4);
  const frozen = Object.freeze([1, 2]);
  assert.equal(count(frozen, 1), 1);
});

// countIf -----------------------------------------------------------------------

test('countIf: every iterable shape', () => {
  const even = (v: any) => v % 2 === 0;
  assert.equal(countIf([1, 2, 4], even), 2);
  assert.equal(countIf(once([1, 2, 4]), even), 2);
  assert.equal(countIf(new Set([1, 2, 2]), even), 1);
  assert.equal(countIf(new Map([[1, 2]]).values(), even), 1);
  assert.equal(countIf([], even), 0);
});

test('countIf: once per element in order, passing only the value', () => {
  const seen: any[] = [];
  countIf([3, 1, 2], (...args) => {
    seen.push(args);
    return true;
  });
  assert.deepEqual(seen, [[3], [1], [2]]);
});

test('countIf: a truthy answer counts, as an if would read it', () => {
  assert.equal(
    untyped(countIf)([0, 1, 2], (v: any) => v),
    2,
  );
  assert.equal(
    untyped(countIf)(['', 'a'], (v: any) => v),
    1,
  );
});

test('countIf: a throwing predicate surfaces', () => {
  assert.throws(
    () =>
      countIf([1], () => {
        throw new SyntaxError('mine');
      }),
    SyntaxError,
  );
});

// counter -----------------------------------------------------------------------

test('counter: a fresh Map from any iterable', () => {
  const expected = new Map([
    ['a', 2],
    ['b', 1],
  ]);
  assert.ok(counter([]) instanceof Map);
  assert.equal(counter([]).size, 0);
  assert.deepEqual(counter(['a', 'b', 'a']), expected);
  assert.deepEqual(counter(once(['a', 'b', 'a'])), expected);
  assert.deepEqual(counter('aba'), expected);
  assert.deepEqual(
    counter(
      new Map([
        [1, 'a'],
        [2, 'b'],
        [3, 'a'],
      ]).values(),
    ),
    expected,
  );
  assert.deepEqual(counter(new Set(['a'])), new Map([['a', 1]]));
});

test('counter: keys in the order first seen', () => {
  assert.deepEqual([...counter([3, 1, 3, 2]).keys()], [3, 1, 2]);
});

test('counter: Map keys, so NaN is one key, 0 and -0 are one, types stay apart', () => {
  assert.equal(counter([NaN, NaN]).get(NaN), 2);
  assert.equal(counter([0, -0]).get(0), 2);
  const mixed = counter(untyped([1, '1']));
  assert.equal(mixed.get(1), 1);
  assert.equal(mixed.get('1'), 1);
  const a = {};
  const objects = counter([a, {}, a]);
  assert.equal(objects.get(a), 2);
  assert.equal(objects.size, 2);
});

test('counter: a generator is read once', () => {
  const source = new Source(['x', 'y']);
  counter(source);
  assert.equal(source.iterators, 1);
  assert.equal(source.nexts, 3);
});

// reduceMany --------------------------------------------------------------------

test('reduceMany: empty input returns the seeds', () => {
  const seed: any[] = [];
  const result = reduceMany([], add, 7, add, 'x', add, seed);
  assert.equal(result[0], 7);
  assert.equal(result[1], 'x');
  assert.equal(result[2], seed);
});

test('reduceMany: each fold keeps its own accumulator type', () => {
  const [total, biggest, joined] = reduceMany(
    [1, 3, 2],
    (a, v) => a + v,
    0,
    Math.max,
    -Infinity,
    (a, v) => a + String(v),
    '',
  );
  assert.equal(total, 6);
  assert.equal(biggest, 3);
  assert.equal(joined, '132');
});

test('reduceMany: every iterable shape, a generator traversed exactly once', () => {
  const inc = (a: any) => a + 1;
  assert.deepEqual(reduceMany(new Set([1, 1, 2]), add, 0, inc, 0), [3, 2]);
  assert.deepEqual(reduceMany(once([1, 2]), add, 0, inc, 0), [3, 2]);
  assert.deepEqual(
    reduceMany(new Map([[1, 5]]).values(), add, 0, inc, 0),
    [5, 1],
  );
  const source = new Source([1, 2, 3]);
  reduceMany(source, add, 0, inc, 0);
  assert.equal(source.iterators, 1);
  assert.equal(source.nexts, 4);
});

test('reduceMany: a left fold, folds applied in argument order per element', () => {
  const trace: any[] = [];
  const fold = (name: any) => (a: any, v: any) => {
    trace.push(name + v);
    return a + v;
  };
  const [first, second] = reduceMany([1, 2], fold('a'), 10, fold('b'), 20);
  assert.deepEqual(trace, ['a1', 'b1', 'a2', 'b2']);
  assert.equal(first, 13);
  assert.equal(second, 23);
});

test('reduceMany: the operation sees the accumulator and the value, nothing else', () => {
  const seen: any[] = [];
  const op = (...args: any[]) => {
    seen.push(args);
    return args[0];
  };
  reduceMany([5], op, 1, op, 2);
  assert.deepEqual(seen, [
    [1, 5],
    [2, 5],
  ]);
});

test('reduceMany: an odd count of folds and seeds is a TypeError', () => {
  assert.throws(() => untyped(reduceMany)([1], add), TypeError);
  assert.throws(() => untyped(reduceMany)([1], add, 0, add), TypeError);
});

test('reduceMany: arity is unbounded in JavaScript', () => {
  const folds = [];
  for (let i = 0; i < 12; i++) folds.push(add, i);
  assert.deepEqual(
    untyped(reduceMany)([1], ...folds),
    Array.from({ length: 12 }, (_, i) => i + 1),
  );
  assert.deepEqual(untyped(reduceMany)([1, 2], add, 0), [3]);
  assert.deepEqual(untyped(reduceMany)([1, 2]), []);
});

test('reduceMany: a throw from an operation surfaces', () => {
  const boom = () => {
    throw new URIError('mine');
  };
  assert.throws(() => reduceMany([1], boom, 0, add, 0), URIError);
});

// sort --------------------------------------------------------------------------

test('sort: numeric, where the default sort would go by text', () => {
  assert.deepEqual(sort([2, 10, 1]), [1, 2, 10]);
  assert.deepEqual(sort([-1, -10, 5]), [-10, -1, 5]);
});

test('sort: returns the same array, modified', () => {
  const values = [3, 1, 2];
  assert.equal(sort(values), values);
  assert.deepEqual(values, [1, 2, 3]);
});

test('sort: the empty and the one-element array', () => {
  assert.deepEqual(sort([]), []);
  assert.deepEqual(sort([1]), [1]);
});

test('sort: Infinity and -Infinity, where a - b gives NaN', () => {
  assert.deepEqual(sort([Infinity, -Infinity, 0, Infinity, -Infinity]), [
    -Infinity,
    -Infinity,
    0,
    Infinity,
    Infinity,
  ]);
  assert.deepEqual(sort([1, Infinity, Infinity, -1]), [
    -1,
    1,
    Infinity,
    Infinity,
  ]);
});

test('sort: a large array against the typed array sort, which is numeric', () => {
  const values = randomIntegers(1707, 300_000, 1e9).map((v) => v - 5e8);
  const expected = Array.from(Float64Array.from(values).sort());
  assert.deepEqual(sort(values), expected);
});

test('sort: already sorted, reversed and constant runs', () => {
  const n = 100_000;
  const ascending = Array.from({ length: n }, (_, i) => i);
  assert.deepEqual(sort([...ascending]), ascending);
  assert.deepEqual(sort([...ascending].reverse()), ascending);
  assert.deepEqual(sort(new Array(n).fill(7)), new Array(n).fill(7));
});

test('sort: a NaN goes after every number, Infinity included', () => {
  assert.deepEqual(sort([3, NaN, 1, 2]), [1, 2, 3, NaN]);
  assert.deepEqual(sort([NaN, Infinity, NaN, -Infinity, 0]), [
    -Infinity,
    0,
    Infinity,
    NaN,
    NaN,
  ]);
  assert.deepEqual(sort([NaN, NaN]), [NaN, NaN]);
});

test('sort: NaNs through a large array, against the typed array sort', () => {
  const values = randomIntegers(1708, 5_000, 1e6).map((v, i) =>
    i % 7 === 3 ? NaN : v - 5e5,
  );
  const expected = Array.from(Float64Array.from(values).sort());
  assert.deepEqual(sort(values), expected);
});

// isSorted ----------------------------------------------------------------------

test('isSorted: empty and single-element input is sorted', () => {
  assert.equal(isSorted([]), true);
  assert.equal(isSorted([1]), true);
  assert.equal(isSorted(once([])), true);
  assert.equal(isSorted([NaN]), true);
});

test('isSorted: non-strict, equal neighbours are sorted', () => {
  assert.equal(isSorted([1, 1, 2]), true);
  assert.equal(isSorted([2, 1]), false);
  assert.equal(isSorted(['a', 'b', 'b']), true);
  assert.equal(isSorted([1n, 2n]), true);
});

test('isSorted: a NaN neighbour makes it unsorted, from any position', () => {
  assert.equal(isSorted([NaN, 1]), false);
  assert.equal(isSorted([1, NaN]), false);
  assert.equal(isSorted([1, NaN, 2]), false);
  assert.equal(isSorted([NaN, NaN]), false);
});

test('isSorted: every iterable shape', () => {
  assert.equal(isSorted(once([1, 2])), true);
  assert.equal(isSorted(once([2, 1])), false);
  assert.equal(isSorted(new Set([1, 2])), true);
  assert.equal(isSorted(new Map([[0, 1]]).values()), true);
});

test('isSorted: stops at the first pair out of order, closing the source', () => {
  const source = new Source([1, 3, 2, 9, 9]);
  assert.equal(isSorted(source), false);
  assert.equal(source.nexts, 3);
  assert.equal(source.returns, 1);
});

test('isSorted: an endless descent stops', () => {
  function* falling() {
    for (let i = 0; ; i--) yield i;
  }
  assert.equal(isSorted(falling()), false);
});

test('isSorted: the comparator is shaped as sort takes it', () => {
  const descending = (a: any, b: any) => b - a;
  assert.equal(isSorted([3, 2, 2, 1], descending), true);
  assert.equal(isSorted([1, 2], descending), false);
  assert.equal(
    isSorted([{ a: 1 }, { a: 2 }], (x, y) => x.a - y.a),
    true,
  );
});

test('isSorted: a comparator answering NaN counts as 0', () => {
  assert.equal(
    isSorted([3, 1], () => NaN),
    true,
  );
});

test('isSorted: cmp(previous, value), one call per pair, stopping at the first fault', () => {
  const calls: any[] = [];
  isSorted([1, 2, 3], (a, b) => {
    calls.push([a, b]);
    return -1;
  });
  assert.deepEqual(calls, [
    [1, 2],
    [2, 3],
  ]);
  let count_ = 0;
  isSorted([3, 2, 1, 0], () => {
    count_++;
    return 1;
  });
  assert.equal(count_, 1);
});

test('isSorted: agrees with a pairwise reference over every small array', () => {
  for (const values of arraysOver([0, 1, 2], 6)) {
    const expected = values.every((v, i) => i === 0 || values[i - 1] <= v);
    assert.equal(isSorted(values), expected);
    assert.equal(
      isSorted(values, (a, b) => a - b),
      expected,
    );
  }
});

// transform ---------------------------------------------------------------------

test('transform: in place, returning the same array', () => {
  const values = [1, 2];
  assert.equal(
    transform(values, (v) => v * 2),
    values,
  );
  assert.deepEqual(values, [2, 4]);
});

test('transform: empty input comes back, and f is not called', () => {
  const values: any[] = [];
  let calls = 0;
  assert.equal(
    transform(values, (v) => {
      calls++;
      return v;
    }),
    values,
  );
  assert.equal(calls, 0);
});

test('transform: passes the value alone, so parseInt is safe', () => {
  assert.deepEqual(untyped(transform)(['1', '2', '3'], parseInt), [1, 2, 3]);
});

test('transform: front to back, f seeing what it has already written', () => {
  const values = [1, 1, 1, 1];
  let i = -1;
  transform(values, (v) => {
    i++;
    return i === 0 ? v : values[i - 1] + v;
  });
  assert.deepEqual(values, [1, 2, 3, 4]);
});

test('transform: other references see the change', () => {
  const values = [1];
  const alias = values;
  transform(values, (v) => v + 1);
  assert.deepEqual(alias, [2]);
});

// partition ---------------------------------------------------------------------

test('partition: stable in both groups, kept first', () => {
  assert.deepEqual(
    partition([1, 2, 3, 4, 5], (v) => v % 2 === 1),
    [
      [1, 3, 5],
      [2, 4],
    ],
  );
});

test('partition: two empty groups for empty input, always fresh', () => {
  const [a, b] = partition([], () => true);
  assert.deepEqual([a, b], [[], []]);
  assert.notEqual(a, b);
});

test('partition: every iterable shape', () => {
  const big = (v: any) => v > 1;
  const expected = [[2], [1]];
  assert.deepEqual(partition(once([1, 2]), big), expected);
  assert.deepEqual(partition(new Set([1, 2]), big), expected);
  assert.deepEqual(
    partition(
      new Map([
        [0, 1],
        [1, 2],
      ]).values(),
      big,
    ),
    expected,
  );
});

test('partition: the predicate once per element, in order', () => {
  const seen: any[] = [];
  partition([3, 1], (...args) => {
    seen.push(args);
    return false;
  });
  assert.deepEqual(seen, [[3], [1]]);
});

test('partition: leaves the input alone, and the groups are not the input', () => {
  const values = Object.freeze([1, 2]);
  const [kept] = partition(values, () => true);
  assert.notEqual(kept, values);
  kept.push(3);
  assert.deepEqual([...values], [1, 2]);
});

// takeWhile, dropWhile ----------------------------------------------------------

test('takeWhile: the leading run', () => {
  const small = (v: any) => v < 3;
  assert.deepEqual([...takeWhile([1, 2, 3, 1], small)], [1, 2]);
  assert.deepEqual([...takeWhile([3, 1], small)], []);
  assert.deepEqual([...takeWhile([1, 2], small)], [1, 2]);
  assert.deepEqual([...takeWhile([], small)], []);
});

test('takeWhile: every iterable shape', () => {
  const small = (v: any) => v < 3;
  assert.deepEqual([...takeWhile(once([1, 5]), small)], [1]);
  assert.deepEqual([...takeWhile(new Set([1, 5]), small)], [1]);
  assert.deepEqual([...takeWhile(new Map([[0, 1]]).values(), small)], [1]);
});

test('takeWhile: reads nothing before the first next()', () => {
  const source = new Source([1, 2]);
  let calls = 0;
  const result = takeWhile(source, () => {
    calls++;
    return true;
  });
  assert.equal(source.iterators, 0);
  assert.equal(calls, 0);
  assert.equal(result.next().value, 1);
  assert.equal(source.nexts, 1);
});

test('takeWhile: stops reading at the first failure, closing the source', () => {
  const source = new Source([1, 9, 2, 3]);
  const calls: any[] = [];
  const taken = [
    ...takeWhile(source, (v) => {
      calls.push(v);
      return v < 5;
    }),
  ];
  assert.deepEqual(taken, [1]);
  assert.deepEqual(calls, [1, 9]);
  assert.equal(source.nexts, 2);
  assert.equal(source.returns, 1);
});

test('takeWhile: an endless source works', () => {
  assert.deepEqual([...takeWhile(naturals(), (v) => v < 3)], [0, 1, 2]);
});

test('takeWhile: returning early from the generator closes the source', () => {
  const source = new Source([1, 2, 3]);
  const taken = takeWhile(source, () => true);
  taken.next();
  taken.return(undefined);
  assert.equal(source.returns, 1);
});

test('dropWhile: everything after the leading run', () => {
  const small = (v: any) => v < 3;
  assert.deepEqual([...dropWhile([1, 2, 3, 1], small)], [3, 1]);
  assert.deepEqual([...dropWhile([3, 1], small)], [3, 1]);
  assert.deepEqual([...dropWhile([1, 2], small)], []);
  assert.deepEqual([...dropWhile([], small)], []);
});

test('dropWhile: every iterable shape', () => {
  const small = (v: any) => v < 3;
  assert.deepEqual([...dropWhile(once([1, 5]), small)], [5]);
  assert.deepEqual([...dropWhile(new Set([1, 5]), small)], [5]);
  assert.deepEqual([...dropWhile(new Map([[0, 5]]).values(), small)], [5]);
});

test('dropWhile: the predicate never runs after its first failure', () => {
  const calls: any[] = [];
  const rest = [
    ...dropWhile([1, 9, 1, 2], (v) => {
      calls.push(v);
      return v < 5;
    }),
  ];
  assert.deepEqual(rest, [9, 1, 2]);
  assert.deepEqual(calls, [1, 9]);
});

test('dropWhile: reads nothing before the first next()', () => {
  const source = new Source([1, 2]);
  dropWhile(source, () => true);
  assert.equal(source.iterators, 0);
});

test('dropWhile: lazy past the run, so an endless source works', () => {
  const rest = dropWhile(naturals(), (v) => v < 3);
  assert.equal(rest.next().value, 3);
  assert.equal(rest.next().value, 4);
  rest.return(undefined);
});

test('takeWhile and dropWhile cover the sequence', () => {
  for (const values of arraysOver([0, 1, 2], 6)) {
    const small = (v: any) => v < 2;
    assert.deepEqual(
      [...takeWhile(values, small), ...dropWhile(values, small)],
      values,
    );
  }
});

test('each returns a generator that is consumed once', () => {
  const taken = takeWhile([1], () => true);
  assert.deepEqual([...taken], [1]);
  assert.deepEqual([...taken], []);
});

// rotate ------------------------------------------------------------------------

test('rotate: positive is left, in place, returning the same array', () => {
  const values = [1, 2, 3, 4];
  assert.equal(rotate(values, 1), values);
  assert.deepEqual(values, [2, 3, 4, 1]);
});

test('rotate: negative is the other way, and any integer is in range', () => {
  assert.deepEqual(rotate([1, 2, 3], -1), [3, 1, 2]);
  assert.deepEqual(rotate([1, 2, 3], 3), [1, 2, 3]);
  assert.deepEqual(rotate([1, 2, 3], 4), [2, 3, 1]);
  assert.deepEqual(rotate([1, 2, 3], -3), [1, 2, 3]);
  assert.deepEqual(rotate([1, 2, 3], 1e15), [2, 3, 1]);
  const huge = Number(BigInt(Number.MAX_VALUE) % 3n);
  assert.deepEqual(
    rotate([1, 2, 3], Number.MAX_VALUE),
    rotate([1, 2, 3], huge),
  );
  assert.deepEqual(rotate([1, 2, 3], -0), [1, 2, 3]);
});

test('rotate: empty input is unchanged for any integer', () => {
  const values: any[] = [];
  assert.equal(rotate(values, 5), values);
  assert.deepEqual(rotate([], -3), []);
});

test('rotate: a non-integer k is a RangeError', () => {
  for (const k of [1.5, NaN, Infinity, -Infinity]) {
    assert.throws(() => rotate([1, 2], k), RangeError, String(k));
  }
  assert.throws(() => untyped(rotate)([1, 2], '1'), RangeError);
  assert.throws(() => untyped(rotate)([1, 2]), RangeError);
  assert.throws(() => rotate([], 0.5), RangeError);
});

test('rotate: agrees with slice and concat over every small array and k', () => {
  for (const values of arraysOver([0, 1, 2], 5)) {
    for (let k = -8; k <= 8; k++) {
      const n = values.length;
      const shift = n === 0 ? 0 : ((k % n) + n) % n;
      const expected = [...values.slice(shift), ...values.slice(0, shift)];
      assert.deepEqual(rotate([...values], k), expected);
    }
  }
});

test('rotate: past the size where a spread would overflow the stack', () => {
  const n = 500_000;
  const values = Array.from({ length: n }, (_, i) => i);
  rotate(values, 123_456);
  assert.equal(values[0], 123_456);
  assert.equal(values[n - 123_456], 0);
  assert.equal(values[n - 1], 123_455);
});

// chunk, windows ----------------------------------------------------------------

test('chunk: n below 1 or not an integer fails at the call, not at the first next()', () => {
  for (const n of [0, -1, 1.5, NaN, Infinity]) {
    assert.throws(() => chunk([1], n), RangeError, String(n));
  }
  assert.throws(() => untyped(chunk)([1], '1'), RangeError);
  assert.throws(() => untyped(chunk)([1]), RangeError);
});

test('chunk: the last block short, one short block for n past the length', () => {
  assert.deepEqual([...chunk([1, 2, 3], 2)], [[1, 2], [3]]);
  assert.deepEqual([...chunk([1, 2], 5)], [[1, 2]]);
  assert.deepEqual([...chunk([1, 2], 1)], [[1], [2]]);
  assert.deepEqual([...chunk([], 3)], []);
});

test('chunk: blocks that do not overlap, and put back together are the input', () => {
  for (const values of arraysOver([0, 1], 7)) {
    for (let n = 1; n <= 8; n++) {
      const blocks = [...chunk(values, n)];
      assert.deepEqual(blocks.flat(), values);
      for (const block of blocks.slice(0, -1)) assert.equal(block.length, n);
      assert.equal(blocks.length, Math.ceil(values.length / n));
    }
  }
});

test('chunk: each block is a fresh array', () => {
  const values = [1, 2, 3, 4];
  const blocks = [...chunk(values, 2)];
  blocks[0][0] = 99;
  assert.deepEqual(values, [1, 2, 3, 4]);
  assert.deepEqual(blocks[1], [3, 4]);
});

test('chunk: lazy, a block read only when it is asked for', () => {
  const { values, tally } = tracked(Array.from({ length: 1000 }, (_, i) => i));
  const blocks = chunk(values, 10);
  assert.equal(tally.reads, 0);
  assert.deepEqual(blocks.next().value, [0, 1, 2, 3, 4, 5, 6, 7, 8, 9]);
  assert.equal(tally.reads, 10);
  blocks.next();
  assert.equal(tally.reads, 20);
  blocks.return(undefined);
});

test('windows: n below 1 or not an integer fails at the call', () => {
  for (const n of [0, -1, 1.5, NaN, Infinity]) {
    assert.throws(() => windows([1], n), RangeError, String(n));
  }
  assert.throws(() => untyped(windows)([1]), RangeError);
});

test('windows: n longer than the input and empty input yield nothing', () => {
  assert.deepEqual([...windows([1, 2], 3)], []);
  assert.deepEqual([...windows([], 1)], []);
});

test('windows: length - n + 1 of them, n - 1 overlap, each exactly n long', () => {
  assert.deepEqual(
    [...windows([1, 2, 3], 2)],
    [
      [1, 2],
      [2, 3],
    ],
  );
  for (const values of arraysOver([0, 1], 7)) {
    for (let n = 1; n <= 8; n++) {
      const all = [...windows(values, n)];
      assert.equal(all.length, Math.max(0, values.length - n + 1));
      all.forEach((window, i) => {
        assert.deepEqual(window, values.slice(i, i + n));
      });
    }
  }
});

test('windows: each is a fresh array', () => {
  const values = [1, 2, 3];
  const all = [...windows(values, 2)];
  all[0][1] = 99;
  assert.deepEqual(all[1], [2, 3]);
  assert.deepEqual(values, [1, 2, 3]);
});

test('windows: lazy, and an array of a million costs only what is read', () => {
  const { values, tally } = tracked(
    Array.from({ length: 1_000_000 }, (_, i) => i),
  );
  const all = windows(values, 3);
  assert.equal(tally.reads, 0);
  all.next();
  all.next();
  assert.equal(tally.reads, 6);
  all.return(undefined);
});

// uniqueBy ----------------------------------------------------------------------

test('uniqueBy: the first of each adjacent run survives, in place', () => {
  const a = { k: 1, tag: 'first' };
  const b = { k: 1, tag: 'second' };
  const c = { k: 2, tag: 'third' };
  const values = [a, b, c];
  assert.equal(
    uniqueBy(values, (o) => o.k),
    values,
  );
  assert.equal(values.length, 2);
  assert.equal(values[0], a);
  assert.equal(values[1], c);
});

test('uniqueBy: adjacent, not distinct', () => {
  assert.deepEqual(
    uniqueBy([1, 2, 1, 1], (v) => v),
    [1, 2, 1],
  );
});

test('uniqueBy: empty input comes back and the key is not called', () => {
  const values: any[] = [];
  let calls = 0;
  assert.equal(
    uniqueBy(values, (v) => {
      calls++;
      return v;
    }),
    values,
  );
  assert.equal(calls, 0);
});

test('uniqueBy: SameValueZero on keys, as count and Map have it', () => {
  const same = (v: any) => v;
  assert.deepEqual(uniqueBy([NaN, NaN, 1], same), [NaN, 1]);
  assert.equal(uniqueBy([0, -0], same).length, 1);
  assert.ok(Object.is(uniqueBy([-0, 0], same)[0], -0), 'the first survives');
  assert.equal(uniqueBy(untyped([1, '1']), same).length, 2);
  assert.equal(uniqueBy([{}, {}], same).length, 2);
});

test('uniqueBy: the key once per element, in order', () => {
  const calls: any[] = [];
  uniqueBy([3, 3, 1], (...args) => {
    calls.push(args);
    return args[0];
  });
  assert.deepEqual(calls, [[3], [3], [1]]);
});

test('uniqueBy: agrees with a reference over every small array', () => {
  for (const values of arraysOver([0, 1, 2], 6)) {
    const expected = values.filter((v, i) => i === 0 || v !== values[i - 1]);
    assert.deepEqual(
      uniqueBy([...values], (v) => v),
      expected,
    );
  }
});

// getOr -------------------------------------------------------------------------

test('getOr: a stored falsy value is returned, never replaced', () => {
  for (const stored of [0, -0, '', false, null, NaN, 0n]) {
    const map = new Map([['k', stored]]);
    const got = getOr(map, 'k', untyped(7));
    assert.ok(Object.is(got, stored), String(stored));
  }
});

test('getOr: a key stored as undefined answers undefined, not the fallback', () => {
  const map = new Map([['k', undefined]]);
  assert.equal(getOr(map, 'k', untyped(7)), undefined);
});

test('getOr: a missing key answers the fallback, whichever it is', () => {
  const fallback = {};
  assert.equal(getOr(new Map(), 'k', fallback), fallback);
  assert.equal(getOr(new Map(), 'k', undefined), undefined);
  assert.equal(getOr(new Map([['a', 1]]), 'b', 2), 2);
});

test('getOr: Map equality, so NaN finds NaN and 0 finds -0', () => {
  assert.equal(getOr(new Map([[NaN, 1]]), NaN, 9), 1);
  assert.equal(getOr(new Map([[0, 1]]), -0, 9), 1);
  assert.equal(getOr(new Map([[1, 1]]), untyped('1'), 9), 9);
});

test('getOr: the map is never modified', () => {
  const map = new Map([['a', 1]]);
  getOr(map, 'b', 2);
  getOr(map, 'a', 2);
  assert.deepEqual([...map], [['a', 1]]);
});

test('getOr: anything else than a Map is a TypeError', () => {
  assert.throws(() => untyped(getOr)({ a: 1 }, 'a', 0), TypeError);
});

// nthElement --------------------------------------------------------------------

function assertSelected(values: any, k: any, original: any) {
  const sorted = [...original].sort(numeric);
  assert.deepEqual([...values].sort(numeric), sorted, 'a permutation');
  assert.equal(values[k], sorted[k]);
  for (let i = 0; i < k; i++) assert.ok(!(values[k] < values[i]));
  for (let i = k + 1; i < values.length; i++) {
    assert.ok(!(values[i] < values[k]));
  }
}

test('nthElement: every position of every small array, and the two sides', () => {
  for (const original of arraysOver([0, 1, 2], 6)) {
    for (let k = 0; k < original.length; k++) {
      const values = [...original];
      const got = nthElement(values, k);
      assert.equal(got, [...original].sort(numeric)[k]);
      assertSelected(values, k, original);
    }
  }
});

test('nthElement: k out of range or not an integer is a RangeError', () => {
  for (const k of [-1, 3, 1.5, NaN, Infinity]) {
    assert.throws(() => nthElement([1, 2, 3], k), RangeError, String(k));
  }
  assert.throws(() => nthElement([], 0), RangeError);
  assert.throws(() => untyped(nthElement)([1], '0'), RangeError);
  assert.throws(() => untyped(nthElement)([1]), RangeError);
});

test('nthElement: compares with <, never as text', () => {
  assert.equal(nthElement([10, 9, 1], 1), 9);
  assert.equal(nthElement(['b', 'a', 'c'], 0), 'a');
  assert.equal(nthElement([3n, 1n, 2n], 2), 3n);
  assert.equal(nthElement([Infinity, -Infinity, 0], 2), Infinity);
});

test('nthElement: a NaN leaves the answer unspecified but ends, keeping the elements', () => {
  for (const original of arraysOver([NaN, 0, 1], 5)) {
    for (let k = 0; k < original.length; k++) {
      const values = [...original];
      nthElement(values, k);
      assert.equal(values.length, original.length);
      assert.equal(
        values.filter((v) => v !== v).length,
        original.filter((v) => v !== v).length,
      );
    }
  }
});

test('nthElement: loops, so a million of any shape does not reach the stack', () => {
  const n = 1_000_000;
  const shapes = {
    ascending: Array.from({ length: n }, (_, i) => i),
    descending: Array.from({ length: n }, (_, i) => n - i),
    constant: new Array(n).fill(5),
    organ: Array.from({ length: n }, (_, i) => Math.min(i, n - i)),
  };
  for (const [name, values] of Object.entries(shapes)) {
    const sorted = Float64Array.from(values).sort();
    assert.equal(nthElement(values, n >> 1), sorted[n >> 1], name);
  }
});

// merge -------------------------------------------------------------------------

test('merge: two sorted sequences into one, numbers as numbers', () => {
  assert.deepEqual(merge([1, 10], [2, 3]), [1, 2, 3, 10]);
  assert.deepEqual(merge([], [1]), [1]);
  assert.deepEqual(merge([1], []), [1]);
  assert.deepEqual(merge([], []), []);
});

test('merge: stable, the element of a before an equal one of b', () => {
  const item = (v: number, from: string) => ({ v, from, valueOf: () => v });
  const a = [item(1, 'a')];
  const b = [item(1, 'b')];
  const merged = merge(a, b);
  assert.equal(merged[0], a[0]);
  assert.equal(merged[1], b[0]);
});

test('merge: every iterable shape, each read once, to its end and no further', () => {
  assert.deepEqual(merge(once([1]), new Set([2])), [1, 2]);
  assert.deepEqual(merge(new Map([[0, 2]]).values(), once([1])), [1, 2]);
  const a = new Source([1, 3]);
  const b = new Source([2]);
  merge(a, b);
  assert.equal(a.iterators, 1);
  assert.equal(b.iterators, 1);
  assert.equal(a.nexts, 3);
  assert.equal(b.nexts, 2);
});

test('merge: the inputs are never modified and the result is fresh', () => {
  const a = Object.freeze([1, 3]);
  const b = Object.freeze([2]);
  const merged = merge(a, b);
  assert.deepEqual(merged, [1, 2, 3]);
  assert.notEqual(merged, a);
  const only = [1];
  assert.notEqual(merge(only, []), only);
});

test('merge: unsorted input is the same elements in some order, never a crash', () => {
  for (const a of arraysOver([0, 1, 2], 4)) {
    for (const b of arraysOver([0, 1, 2], 3)) {
      const merged = merge(a, b);
      assert.deepEqual([...merged].sort(numeric), [...a, ...b].sort(numeric));
    }
  }
});

test('merge: sorted input agrees with a concatenate-and-sort reference', () => {
  const sortedOnly = [...arraysOver([0, 1, 2], 4)].filter((v) =>
    v.every((x, i) => i === 0 || v[i - 1] <= x),
  );
  for (const a of sortedOnly) {
    for (const b of sortedOnly) {
      assert.deepEqual(merge(a, b), [...a, ...b].sort(numeric));
    }
  }
});

test('merge: a loop, so two million elements do not reach the stack', () => {
  const n = 1_000_000;
  const a = Array.from({ length: n }, (_, i) => 2 * i);
  const b = Array.from({ length: n }, (_, i) => 2 * i + 1);
  const merged = merge(a, b);
  assert.equal(merged.length, 2 * n);
  assert.equal(merged[12_345], 12_345);
  assert.equal(merged[2 * n - 1], 2 * n - 1);
});

// smallest, largest -------------------------------------------------------------

test('smallest and largest: sorted, ascending and descending', () => {
  const values = [5, 1, 4, 2, 3];
  assert.deepEqual(smallest(values, 2), [1, 2]);
  assert.deepEqual(largest(values, 2), [5, 4]);
});

test('smallest and largest: k = 0 is empty, k at or past the length is everything', () => {
  assert.deepEqual(smallest([2, 1], 0), []);
  assert.deepEqual(largest([2, 1], 0), []);
  assert.deepEqual(smallest([2, 1], 2), [1, 2]);
  assert.deepEqual(largest([2, 1], 2), [2, 1]);
  assert.deepEqual(smallest([2, 1], 99), [1, 2]);
  assert.deepEqual(largest([2, 1], 99), [2, 1]);
  assert.deepEqual(smallest([], 0), []);
  assert.deepEqual(largest([], 3), []);
});

test('smallest and largest: k negative or not an integer is a RangeError', () => {
  for (const k of [-1, 1.5, NaN, Infinity]) {
    assert.throws(() => smallest([1, 2], k), RangeError, String(k));
    assert.throws(() => largest([1, 2], k), RangeError, String(k));
  }
  assert.throws(() => untyped(smallest)([1]), RangeError);
  assert.throws(() => untyped(largest)([1]), RangeError);
});

test('smallest and largest: every iterable shape', () => {
  const set = new Set([3, 1, 2]);
  assert.deepEqual(smallest(set, 1), [1]);
  assert.deepEqual(largest(set, 1), [3]);
  assert.deepEqual(smallest(once([3, 1]), 1), [1]);
  assert.deepEqual(largest(once([3, 1]), 1), [3]);
  assert.deepEqual(smallest(new Map([[0, 2]]).values(), 1), [2]);
  assert.deepEqual(smallest('cab', 2), ['a', 'b']);
});

test('smallest and largest: the input is never modified, the result never aliases it', () => {
  const values = Object.freeze([3, 1, 2]);
  assert.deepEqual(smallest(values, 2), [1, 2]);
  assert.deepEqual(largest(values, 2), [3, 2]);
  const whole = [1, 2];
  assert.notEqual(smallest(whole, 5), whole);
  assert.notEqual(largest(whole, 5), whole);
});

test('smallest and largest: < as the order, so numbers are not text', () => {
  assert.deepEqual(smallest([10, 9], 1), [9]);
  assert.deepEqual(largest([10, 9], 1), [10]);
  assert.deepEqual(smallest([Infinity, -Infinity], 1), [-Infinity]);
  assert.deepEqual(largest([3n, 10n], 1), [10n]);
});

test('smallest and largest: agree with a full sort over every small array', () => {
  for (const values of arraysOver([0, 1, 2], 5)) {
    const sorted = [...values].sort(numeric);
    for (let k = 0; k <= values.length + 1; k++) {
      assert.deepEqual(smallest(values, k), sorted.slice(0, k));
      assert.deepEqual(largest(values, k), [...sorted].reverse().slice(0, k));
    }
  }
});

// chunkBy -----------------------------------------------------------------------

const equal = (a: any, b: any) => a === b;

test('chunkBy: the runs of neighbours the predicate keeps together', () => {
  assert.deepEqual([...chunkBy([1, 1, 2, 3, 3], equal)], [[1, 1], [2], [3, 3]]);
  assert.deepEqual([...chunkBy([], equal)], []);
  assert.deepEqual([...chunkBy([1], equal)], [[1]]);
  assert.deepEqual(
    [...chunkBy([1, 2, 3, 1], (a, b) => b > a)],
    [[1, 2, 3], [1]],
  );
});

test('chunkBy: every iterable shape', () => {
  assert.deepEqual([...chunkBy(once([1, 1]), equal)], [[1, 1]]);
  assert.deepEqual([...chunkBy(new Set([1, 2]), equal)], [[1], [2]]);
  assert.deepEqual([...chunkBy(new Map([[0, 1]]).values(), equal)], [[1]]);
});

test('chunkBy: the predicate on each neighbouring pair, n - 1 times, in order', () => {
  const calls: any[] = [];
  [
    ...chunkBy([1, 2, 3], (...args) => {
      calls.push(args);
      return true;
    }),
  ];
  assert.deepEqual(calls, [
    [1, 2],
    [2, 3],
  ]);
  let single = 0;
  [
    ...chunkBy([1], () => {
      single++;
      return true;
    }),
  ];
  assert.equal(single, 0);
});

test('chunkBy: a run as soon as the element after it starts the next, so it stops reading', () => {
  const source = new Source([1, 1, 2, 9, 9, 9]);
  const runs = chunkBy(source, equal);
  assert.equal(source.iterators, 0);
  assert.deepEqual(runs.next().value, [1, 1]);
  assert.equal(source.nexts, 3);
  runs.return(undefined);
  assert.equal(source.returns, 1);
});

test('chunkBy: an endless source works', () => {
  const runs = chunkBy(
    naturals(),
    (a, b) => Math.floor(a / 3) === Math.floor(b / 3),
  );
  assert.deepEqual(runs.next().value, [0, 1, 2]);
  assert.deepEqual(runs.next().value, [3, 4, 5]);
  runs.return(undefined);
});

test('chunkBy: each run is a fresh array, and together they are the input', () => {
  const values = [1, 1, 2];
  const runs = [...chunkBy(values, equal)];
  runs[0][0] = 9;
  assert.deepEqual(values, [1, 1, 2]);
  for (const array of arraysOver([0, 1, 2], 6)) {
    const all = [...chunkBy(array, equal)];
    assert.deepEqual(all.flat(), array);
    for (const run of all) assert.ok(run.every((v) => v === run[0]));
    all.slice(1).forEach((run, i) => assert.notEqual(run[0], all[i][0]));
  }
});

// zipLongest --------------------------------------------------------------------

test('zipLongest: to the longer one, the shorter filled', () => {
  assert.deepEqual(zipLongest([1, 2], [3], 0), [
    [1, 3],
    [2, 0],
  ]);
  assert.deepEqual(zipLongest([1], [2, 3], 0), [
    [1, 2],
    [0, 3],
  ]);
  assert.deepEqual(zipLongest([], [], 0), []);
});

test('zipLongest: fill defaults to undefined', () => {
  assert.deepEqual(zipLongest([1], [2, 3]), [
    [1, 2],
    [undefined, 3],
  ]);
});

test('zipLongest: a real null or undefined in the data stays, a falsy fill fills', () => {
  assert.deepEqual(zipLongest(untyped([null]), untyped([undefined, 2]), 9), [
    [null, undefined],
    [9, 2],
  ]);
  assert.deepEqual(zipLongest([''], ['', 'a'], ''), [
    ['', ''],
    ['', 'a'],
  ]);
});

test('zipLongest: every iterable shape, each read once and never past its end', () => {
  assert.deepEqual(zipLongest(once([1]), new Set([2]), 0), [[1, 2]]);
  assert.deepEqual(untyped(zipLongest)(new Map([[0, 1]]).values(), 'x', 0), [
    [1, 'x'],
  ]);
  const a = new Source([1, 2, 3]);
  const b = new Source([4]);
  zipLongest(a, b, 0);
  assert.equal(a.iterators, 1);
  assert.equal(b.iterators, 1);
  assert.equal(a.nexts, 4);
  assert.equal(b.nexts, 2);
});

test('zipLongest: each pair is a fresh two-element array', () => {
  const pairs = zipLongest([1, 2], [3, 4], 0);
  assert.notEqual(pairs[0], pairs[1]);
  assert.equal(pairs[0].length, 2);
  pairs[0][0] = 9;
  assert.equal(pairs[1][0], 2);
});

test('zipLongest: agrees with an index reference over every small pair', () => {
  for (const a of arraysOver([0, 1], 4)) {
    for (const b of arraysOver([0, 1], 4)) {
      const n = Math.max(a.length, b.length);
      const expected = Array.from({ length: n }, (_, i) => [
        i < a.length ? a[i] : -1,
        i < b.length ? b[i] : -1,
      ]);
      assert.deepEqual(zipLongest(a, b, -1), expected);
    }
  }
});
