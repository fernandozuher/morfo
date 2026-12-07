import type { Ordered } from './ordered.ts';

/**
 * Rearranges `values` in place into the previous arrangement in
 * lexicographic order, and reports whether there was one.
 *
 * The mirror of nextPermutation(), and it qualifies for the same reason:
 * TypeScript ships nothing here, and the fold is the same twenty lines
 * with every comparison turned around, which is where the mistake goes.
 *
 * On an ascending sequence there is no previous arrangement: `values` is
 * left wrapped around to descending and the result is false, which is
 * what makes a do-while loop over every arrangement terminate. An empty
 * or one-element sequence is left alone and answers false. Duplicates are
 * handled — each distinct arrangement is visited once. Elements are
 * compared with `>`; there is no comparator arm.
 *
 *   do println(arr);
 *   while (prevPermutation(arr));
 *
 * See docs/modules/combinatorics.md.
 */
export function prevPermutation<T extends Ordered>(values: T[]): boolean {
  const n = values.length;

  // The rightmost element with a smaller one after it.
  let pivot = n - 2;
  while (pivot >= 0 && !(values[pivot] > values[pivot + 1])) {
    pivot--;
  }

  if (pivot < 0) {
    reverseRange(values, 0, n - 1);
    return false;
  }

  let predecessor = n - 1;
  while (!(values[pivot] > values[predecessor])) {
    predecessor--;
  }

  const held = values[pivot];
  values[pivot] = values[predecessor];
  values[predecessor] = held;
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
