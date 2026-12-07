/**
 * Rearranges `values` in place into the previous arrangement in
 * lexicographic order, and reports whether there was one.
 *
 * The mirror of nextPermutation(), and missing from JavaScript for the
 * same reason: there is nothing to enumerate arrangements with but a
 * full generator, which builds every one of them to hand back a single
 * step. This allocates nothing.
 *
 * When there is no previous arrangement — an ascending sequence —
 * `values` is left wrapped around to descending and the result is false,
 * matching std::prev_permutation. Empty and single-element input return
 * false untouched.
 *
 * Elements are ordered by JavaScript's own `<`. Duplicates are handled:
 * each distinct arrangement is visited once.
 *
 *   do { consider(values); } while (prevPermutation(values));
 *
 * See docs/modules/combinatorics.md.
 */
export function prevPermutation(values) {
  const n = values.length;

  // Rightmost element with a smaller neighbour to its right.
  let pivot = n - 2;
  while (pivot >= 0 && !(values[pivot + 1] < values[pivot])) {
    pivot--;
  }

  if (pivot < 0) {
    reverseRange(values, 0, n - 1);
    return false;
  }

  let predecessor = n - 1;
  while (!(values[predecessor] < values[pivot])) {
    predecessor--;
  }
  swapAt(values, pivot, predecessor);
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
