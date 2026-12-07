import assert from 'node:assert/strict';
import { test } from 'node:test';

import { combinations } from './combinations.ts';
import { permutations } from './permutations.ts';
import { nextPermutation } from './next_permutation.ts';
import { prevPermutation } from './prev_permutation.ts';

/** Lexicographic by position, written the slow obvious way, as a check. */
function* referenceSelections<T>(
  values: readonly T[],
  r: number,
  ordered: boolean,
  used: number[] = [],
): Generator<T[]> {
  if (used.length === r) {
    yield used.map((i) => values[i]);
    return;
  }
  const from = ordered ? 0 : (used.at(-1) ?? -1) + 1;
  for (let i = from; i < values.length; i++) {
    if (ordered && used.includes(i)) {
      continue;
    }
    used.push(i);
    yield* referenceSelections(values, r, ordered, used);
    used.pop();
  }
}

// --- combinations -----------------------------------------------------

test('combinations yields every selection in lexicographic position order', () => {
  assert.deepEqual(
    [...combinations([1, 2, 3, 4], 2)],
    [
      [1, 2],
      [1, 3],
      [1, 4],
      [2, 3],
      [2, 4],
      [3, 4],
    ],
  );
});

test('combinations agrees with the reference enumeration', () => {
  const values = ['a', 'b', 'c', 'd', 'e'];
  for (let r = 0; r <= values.length; r++) {
    assert.deepEqual(
      [...combinations(values, r)],
      [...referenceSelections(values, r, false)],
      `r = ${r}`,
    );
  }
});

test('combinations counts C(n, r)', () => {
  assert.equal([...combinations([1, 2, 3, 4, 5, 6], 3)].length, 20);
  assert.equal([...combinations([1, 2, 3, 4, 5, 6], 1)].length, 6);
});

test('r === 0 yields exactly one empty selection', () => {
  assert.deepEqual([...combinations([1, 2, 3], 0)], [[]]);
  assert.deepEqual([...combinations([], 0)], [[]]);
});

test('an r past the length yields nothing, and a negative r throws', () => {
  assert.deepEqual([...combinations([1, 2], 3)], []);
  assert.throws(() => combinations([1, 2], -1), RangeError);
  assert.throws(() => combinations([1, 2], 1.5), RangeError);
});

test('combinations selects by position, so duplicates repeat', () => {
  assert.deepEqual([...combinations(['a', 'a'], 1)], [['a'], ['a']]);
});

test('each combination is a fresh array', () => {
  const all = [...combinations([1, 2, 3], 2)];
  all[0][0] = 99;
  assert.deepEqual(all[1], [1, 3]);
});

test('combinations is lazy', () => {
  const huge = Array.from({ length: 60 }, (_, i) => i);
  const first = combinations(huge, 30).next().value;
  assert.deepEqual(
    first,
    Array.from({ length: 30 }, (_, i) => i),
  );
});

// --- permutations -----------------------------------------------------

test('permutations yields every ordering in lexicographic position order', () => {
  assert.deepEqual(
    [...permutations([1, 2, 3])],
    [
      [1, 2, 3],
      [1, 3, 2],
      [2, 1, 3],
      [2, 3, 1],
      [3, 1, 2],
      [3, 2, 1],
    ],
  );
});

test('permutations takes an r, and defaults it to the length', () => {
  assert.deepEqual(
    [...permutations([1, 2, 3], 2)],
    [
      [1, 2],
      [1, 3],
      [2, 1],
      [2, 3],
      [3, 1],
      [3, 2],
    ],
  );
  assert.deepEqual(
    [...permutations([1, 2, 3], 3)],
    [...permutations([1, 2, 3])],
  );
});

test('permutations agrees with the reference enumeration', () => {
  const values = ['a', 'b', 'c', 'd'];
  for (let r = 0; r <= values.length; r++) {
    assert.deepEqual(
      [...permutations(values, r)],
      [...referenceSelections(values, r, true)],
      `r = ${r}`,
    );
  }
});

test('permutations counts n!/(n - r)!', () => {
  assert.equal([...permutations([1, 2, 3, 4, 5])].length, 120);
  assert.equal([...permutations([1, 2, 3, 4, 5], 2)].length, 20);
});

test('r === 0 yields exactly one empty selection', () => {
  assert.deepEqual([...permutations([1, 2, 3], 0)], [[]]);
  assert.deepEqual([...permutations([], 0)], [[]]);
  assert.deepEqual([...permutations([])], [[]]);
});

test('an r past the length yields nothing, and a negative r throws', () => {
  assert.deepEqual([...permutations([1, 2], 3)], []);
  assert.throws(() => permutations([1, 2], -1), RangeError);
  assert.throws(() => permutations([1, 2], 2.5), RangeError);
});

test('permutations selects by position, so duplicates repeat', () => {
  assert.deepEqual(
    [...permutations(['a', 'a'])],
    [
      ['a', 'a'],
      ['a', 'a'],
    ],
  );
});

test('each permutation is a fresh array', () => {
  const all = [...permutations([1, 2, 3])];
  all[0][0] = 99;
  assert.deepEqual(all[1], [1, 3, 2]);
});

test('permutations never sorts the input', () => {
  const values = [3, 1, 2];
  const all = [...permutations(values)];
  assert.deepEqual(values, [3, 1, 2]);
  assert.deepEqual(all[0], [3, 1, 2]);
});

test('permutations is lazy', () => {
  const huge = Array.from({ length: 5000 }, (_, i) => i);
  assert.deepEqual(permutations(huge, 2).next().value, [0, 1]);
});

// --- nextPermutation / prevPermutation --------------------------------

test('nextPermutation steps to the next arrangement', () => {
  const values = [1, 2, 3];
  assert.equal(nextPermutation(values), true);
  assert.deepEqual(values, [1, 3, 2]);
});

test('a do-while over nextPermutation visits every arrangement once', () => {
  const values = [1, 2, 3];
  const seen: number[][] = [];
  do {
    seen.push([...values]);
  } while (nextPermutation(values));
  assert.deepEqual(seen, [...permutations([1, 2, 3])]);
  assert.deepEqual(values, [1, 2, 3], 'wrapped back round to ascending');
});

test('nextPermutation on a descending sequence wraps and reports false', () => {
  const values = [3, 2, 1];
  assert.equal(nextPermutation(values), false);
  assert.deepEqual(values, [1, 2, 3]);
});

test('nextPermutation walks the distinct arrangements of a sequence with duplicates', () => {
  const values = [1, 1, 2];
  const seen: number[][] = [];
  do {
    seen.push([...values]);
  } while (nextPermutation(values));
  assert.deepEqual(seen, [
    [1, 1, 2],
    [1, 2, 1],
    [2, 1, 1],
  ]);
});

test('prevPermutation steps to the previous arrangement', () => {
  const values = [2, 1, 3];
  assert.equal(prevPermutation(values), true);
  assert.deepEqual(values, [1, 3, 2]);
});

test('a do-while over prevPermutation visits every arrangement backwards', () => {
  const values = [3, 2, 1];
  const seen: number[][] = [];
  do {
    seen.push([...values]);
  } while (prevPermutation(values));
  assert.deepEqual(seen, [...permutations([1, 2, 3])].reverse());
  assert.deepEqual(values, [3, 2, 1], 'wrapped back round to descending');
});

test('prevPermutation on an ascending sequence wraps and reports false', () => {
  const values = [1, 2, 3];
  assert.equal(prevPermutation(values), false);
  assert.deepEqual(values, [3, 2, 1]);
});

test('the in-place pair are inverses of each other', () => {
  const values = [1, 4, 2, 3];
  assert.equal(nextPermutation(values), true);
  assert.equal(prevPermutation(values), true);
  assert.deepEqual(values, [1, 4, 2, 3]);
});

test('an empty or one-element sequence has no next or previous', () => {
  const empty: number[] = [];
  assert.equal(nextPermutation(empty), false);
  assert.equal(prevPermutation(empty), false);
  assert.deepEqual(empty, []);

  const one = [7];
  assert.equal(nextPermutation(one), false);
  assert.equal(prevPermutation(one), false);
  assert.deepEqual(one, [7]);
});

test('the in-place pair order strings too', () => {
  const values = ['a', 'c', 'b'];
  assert.equal(nextPermutation(values), true);
  assert.deepEqual(values, ['b', 'a', 'c']);
});
