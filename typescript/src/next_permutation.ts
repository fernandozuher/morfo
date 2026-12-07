import type { Ordered } from './ordered.ts';

/**
 * Rearranges `values` in place into the next arrangement in
 * lexicographic order, and reports whether there was one.
 *
 * TypeScript ships nothing here. permutations() answers a different
 * question: it enumerates from the outside and needs O(n!) time to reach
 * the end, where this steps one arrangement at a time inside a loop the
 * caller already has, allocating nothing.
 *
 * On a descending sequence there is no next arrangement: `values` is left
 * wrapped around to ascending and the result is false, which is what
 * makes the do-while loop over every arrangement terminate. An empty or
 * one-element sequence is left alone and answers false. Duplicates are
 * handled — each distinct arrangement is visited once. Elements are
 * compared with `<`; there is no comparator arm.
 *
 *   do println(arr);
 *   while (nextPermutation(arr));
 *
 * See docs/modules/combinatorics.md.
 */
export function nextPermutation<T extends Ordered>(values: T[]): boolean {
  const n = values.length;

  // The rightmost element with a larger one after it.
  let pivot = n - 2;
  while (pivot >= 0 && !(values[pivot] < values[pivot + 1])) {
    pivot--;
  }

  if (pivot < 0) {
    reverseRange(values, 0, n - 1);
    return false;
  }

  let successor = n - 1;
  while (!(values[pivot] < values[successor])) {
    successor--;
  }

  const held = values[pivot];
  values[pivot] = values[successor];
  values[successor] = held;
  reverseRange(values, pivot + 1, n - 1);
  return true;
}

function reverseRange<T>(values: T[], from: number, to: number): void {
  while (from < to) {
    const held = values[from];
    values[from] = values[to];
    values[to] = held;
    from++;
    to--;
  }
}
