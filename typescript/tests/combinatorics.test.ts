// combinatorics.md, what the shared table cannot reach: errors at the call,
// laziness on enormous inputs, fresh arrays, the order against a reference.
import test from 'node:test';
import assert from 'node:assert/strict';
import {
  combinations,
  nextPermutation,
  permutations,
  prevPermutation,
} from '../src/index.ts';
import { arraysOver, numeric, tracked, untyped } from './support.ts';

// itertools' own order, by recursion over positions: written apart from the
// library, which steps an array of indices.
function allCombinations(values: any, r: any, from = 0): any[][] {
  if (r === 0) return [[]];
  const out = [];
  for (let i = from; i <= values.length - r; i++) {
    for (const rest of allCombinations(values, r - 1, i + 1)) {
      out.push([values[i], ...rest]);
    }
  }
  return out;
}

function allPermutations(values: any, r: any): any[][] {
  if (r === 0) return [[]];
  const out: any[] = [];
  values.forEach((value: any, i: any) => {
    const others = [...values.slice(0, i), ...values.slice(i + 1)];
    for (const rest of allPermutations(others, r - 1)) {
      out.push([value, ...rest]);
    }
  });
  return out;
}

test('combinations: r below 0 or not an integer fails at the call', () => {
  for (const r of [-1, 1.5, NaN, Infinity]) {
    assert.throws(() => combinations([1], r), RangeError, String(r));
  }
  assert.throws(() => untyped(combinations)([1], '1'), RangeError);
  assert.throws(() => untyped(combinations)([1]), RangeError);
});

test('permutations: r below 0 or not an integer fails at the call', () => {
  for (const r of [-1, 1.5, NaN, Infinity]) {
    assert.throws(() => permutations([1], r), RangeError, String(r));
  }
  assert.throws(() => untyped(permutations)([1], '1'), RangeError);
  assert.throws(() => untyped(permutations)([1], null), RangeError);
});

test('combinations and permutations: r above the length yields nothing, without failing', () => {
  assert.deepEqual([...combinations([1], 2)], []);
  assert.deepEqual([...permutations([1], 2)], []);
  assert.deepEqual([...combinations([], 1)], []);
  assert.deepEqual([...permutations([], 1)], []);
});

test('combinations and permutations: r = 0 yields exactly one empty selection', () => {
  assert.deepEqual([...combinations([1, 2], 0)], [[]]);
  assert.deepEqual([...combinations([], 0)], [[]]);
  assert.deepEqual([...permutations([1, 2], 0)], [[]]);
  assert.deepEqual([...permutations([], 0)], [[]]);
});

test('combinations: the order and the count, against a recursive reference', () => {
  for (let n = 0; n <= 8; n++) {
    const values = Array.from({ length: n }, (_, i) => i * 10);
    for (let r = 0; r <= n + 1; r++) {
      assert.deepEqual(
        [...combinations(values, r)],
        allCombinations(values, r),
      );
    }
  }
});

test('permutations: the order and the count, against a recursive reference', () => {
  for (let n = 0; n <= 6; n++) {
    const values = Array.from({ length: n }, (_, i) => i * 10);
    for (let r = 0; r <= n + 1; r++) {
      const expected = r > n ? [] : allPermutations(values, r);
      assert.deepEqual([...permutations(values, r)], expected);
    }
  }
});

test('permutations: r defaults to the length', () => {
  assert.deepEqual(
    [...permutations([1, 2])],
    [
      [1, 2],
      [2, 1],
    ],
  );
  assert.deepEqual(
    [...permutations([1, 2], undefined)],
    [
      [1, 2],
      [2, 1],
    ],
  );
  assert.deepEqual([...permutations([])], [[]]);
});

test('combinations and permutations: by position, repeats yield repeats, unsorted input stays', () => {
  assert.deepEqual([...combinations([1, 1], 1)], [[1], [1]]);
  assert.deepEqual(
    [...permutations([1, 1])],
    [
      [1, 1],
      [1, 1],
    ],
  );
  assert.deepEqual(
    [...combinations([3, 1, 2], 2)],
    [
      [3, 1],
      [3, 2],
      [1, 2],
    ],
  );
});

test('combinations and permutations: each selection is a fresh array', () => {
  for (const all of [
    [...combinations([1, 2, 3], 2)],
    [...permutations([1, 2, 3], 2)],
  ]) {
    assert.equal(new Set(all).size, all.length);
    all[0][0] = 99;
    assert.notEqual(all[1][0], 99);
  }
});

test('combinations and permutations: writing to a selection does not reach the rest', () => {
  const steps = combinations([1, 2, 3], 2);
  const first = steps.next().value;
  first[1] = 99;
  assert.deepEqual(steps.next().value, [1, 3]);
  const orders = permutations([1, 2, 3], 2);
  orders.next().value[0] = 99;
  assert.deepEqual(orders.next().value, [1, 3]);
});

test('combinations and permutations: the input is neither modified nor sorted', () => {
  const values = Object.freeze([3, 1, 2]);
  [...combinations(values, 2)];
  [...permutations(values, 2)];
  assert.deepEqual([...values], [3, 1, 2]);
});

test('combinations: lazy, r reads per step, on input whose count would explode', () => {
  const { values, tally } = tracked(new Array(1_000_000).fill(7));
  const steps = combinations(values, 500);
  assert.equal(tally.reads, 0);
  assert.equal(steps.next().value.length, 500);
  assert.equal(tally.reads, 500);
  steps.next();
  assert.equal(tally.reads, 1000);
  steps.return(undefined);
});

test('permutations: lazy on input whose count would explode', () => {
  const { values, tally } = tracked(new Array(100_000).fill(7));
  const steps = permutations(values, 3);
  assert.equal(tally.reads, 0);
  steps.next();
  steps.next();
  assert.equal(tally.reads, 6);
  steps.return(undefined);
  const twenty = Array.from({ length: 20 }, (_, i) => i);
  const full = permutations(twenty);
  assert.deepEqual(full.next().value, twenty);
  full.return(undefined);
});

test('combinations and permutations: a generator object, spent after one pass', () => {
  const steps = combinations([1, 2], 1);
  assert.deepEqual([...steps], [[1], [2]]);
  assert.deepEqual([...steps], []);
  const orders = permutations([1, 2], 1);
  assert.deepEqual([...orders], [[1], [2]]);
  assert.deepEqual([...orders], []);
});

// nextPermutation, prevPermutation -----------------------------------------------

function distinctOrders(values: any) {
  const seen = new Map();
  for (const order of allPermutations(values, values.length)) {
    seen.set(order.join(','), order);
  }
  return [...seen.values()].sort((a, b) => {
    for (let i = 0; i < a.length; i++) {
      if (a[i] !== b[i]) return a[i] - b[i];
    }
    return 0;
  });
}

test('nextPermutation: walks every distinct arrangement once, then wraps', () => {
  for (const multiset of [
    [1, 2, 3],
    [1, 1, 2],
    [1, 2, 2, 3],
    [5, 5, 5],
    [1, 2, 3, 4, 5],
  ]) {
    const orders = distinctOrders(multiset);
    const values = [...orders[0]];
    for (let i = 1; i < orders.length; i++) {
      assert.equal(nextPermutation(values), true);
      assert.deepEqual(values, orders[i]);
    }
    assert.equal(nextPermutation(values), false);
    assert.deepEqual(values, orders[0], 'wrapped to ascending');
  }
});

test('prevPermutation: walks every distinct arrangement once, then wraps', () => {
  for (const multiset of [
    [1, 2, 3],
    [1, 1, 2],
    [1, 2, 2, 3],
    [5, 5, 5],
    [1, 2, 3, 4, 5],
  ]) {
    const orders = distinctOrders(multiset).reverse();
    const values = [...orders[0]];
    for (let i = 1; i < orders.length; i++) {
      assert.equal(prevPermutation(values), true);
      assert.deepEqual(values, orders[i]);
    }
    assert.equal(prevPermutation(values), false);
    assert.deepEqual(values, orders[0], 'wrapped to descending');
  }
});

test('nextPermutation and prevPermutation: answer false and leave short input alone', () => {
  for (const f of [nextPermutation, prevPermutation]) {
    const empty: any[] = [];
    assert.strictEqual(f(empty), false);
    assert.deepEqual(empty, []);
    const one = [1];
    assert.strictEqual(f(one), false);
    assert.deepEqual(one, [1]);
  }
});

test('nextPermutation and prevPermutation: the host < on the element type', () => {
  const numbers = [9, 10];
  assert.equal(nextPermutation(numbers), true);
  assert.deepEqual(numbers, [10, 9]);
  assert.equal(prevPermutation(numbers), true);
  assert.deepEqual(numbers, [9, 10]);
  const words = ['a', 'b'];
  assert.equal(nextPermutation(words), true);
  assert.deepEqual(words, ['b', 'a']);
  const bigs = [1n, 2n];
  assert.equal(nextPermutation(bigs), true);
  assert.deepEqual(bigs, [2n, 1n]);
});

test('nextPermutation and prevPermutation: inverses over every small array', () => {
  for (const values of arraysOver([0, 1, 2], 5)) {
    const stepped = [...values];
    const hadNext = nextPermutation(stepped);
    if (hadNext) {
      assert.equal(prevPermutation(stepped), true);
      assert.deepEqual(stepped, values);
    } else {
      assert.deepEqual(stepped, [...values].sort(numeric));
    }
  }
});

test('nextPermutation: in place, on the array handed in', () => {
  const values = [1, 2];
  const alias = values;
  nextPermutation(values);
  assert.deepEqual(alias, [2, 1]);
});
