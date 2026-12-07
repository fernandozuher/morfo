/**
 * Rearranges `values` in place into the next arrangement in
 * lexicographic order, and reports whether there was one.
 *
 * JavaScript has neither this nor permutations(), and the way out is
 * usually to enumerate every arrangement and keep one — n! arrays built
 * to look at them one at a time. nextPermutation() steps one arrangement
 * inside the loop the caller already has and allocates nothing, which is
 * why C++ ships it and contest code reaches for it.
 *
 * When there is no next arrangement — a descending sequence — `values`
 * is left wrapped around to ascending and the result is false, which is
 * exactly std::next_permutation's contract and what makes the do-while
 * over every arrangement terminate. Empty and single-element input
 * return false untouched.
 *
 * Elements are ordered by JavaScript's own `<`. Duplicates are handled:
 * each distinct arrangement is visited once, not n! times.
 *
 *   sort(values);
 *   do { consider(values); } while (nextPermutation(values));
 *
 * See docs/modules/combinatorics.md.
 */
export function nextPermutation(values) {
  const n = values.length;

  // Rightmost element with a larger neighbour to its right.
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
  swapAt(values, pivot, successor);
  reverseRange(values, pivot + 1, n - 1);
  return true;
}

function swapAt(values, i, j) {
  const swap = values[i];
  values[i] = values[j];
  values[j] = swap;
}

function reverseRange(values, from, to) {
  while (from < to) {
    swapAt(values, from, to);
    from++;
    to--;
  }
}
