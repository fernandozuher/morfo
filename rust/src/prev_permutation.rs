/// Rearranges `values` in place into the previous arrangement in
/// lexicographic order, reporting whether there was one.
///
/// ```
/// let mut arr = [2, 1, 3];
/// assert!(morfo::prev_permutation(&mut arr));
/// assert_eq!(arr, [1, 3, 2]);
/// ```
///
/// The mirror of [`next_permutation`], and it qualifies on the same
/// ground: std has `sort`, `reverse` and `rotate_*` but no permutation
/// step, and the usual route is the external `itertools` crate.
///
/// When there is no previous arrangement — the sequence is already
/// ascending — it is left **wrapped around** to the descending end and
/// the result is `false`, so a do-while walking the arrangements
/// backwards terminates the same way:
///
/// ```
/// let mut arr = [3, 2, 1];
/// let mut seen = 1;
/// while morfo::prev_permutation(&mut arr) {
///     seen += 1;
/// }
/// assert_eq!(seen, 6);
/// assert_eq!(arr, [3, 2, 1]);
///
/// let mut ascending = [1, 2, 3];
/// assert!(!morfo::prev_permutation(&mut ascending));
/// assert_eq!(ascending, [3, 2, 1]);
/// ```
///
/// Ordering is `T`'s own [`Ord`]; a comparator arm is not offered.
/// Duplicates are handled — each distinct arrangement is walked once.
/// Empty and single-element slices have no previous arrangement:
/// `false`, and the input is left alone. Costs amortized O(1) swaps per
/// call, O(n) worst case, and allocates nothing.
///
/// [`next_permutation`]: crate::next_permutation
///
/// See docs/modules/combinatorics.md.
pub fn prev_permutation<T: Ord>(values: &mut [T]) -> bool {
    let n = values.len();
    if n < 2 {
        return false;
    }

    // The pivot is the last position whose element is larger than its
    // successor; everything to its right is already ascending, so it is
    // the only place the arrangement can shrink.
    let mut pivot = n - 1;
    while pivot > 0 && values[pivot - 1] <= values[pivot] {
        pivot -= 1;
    }
    if pivot == 0 {
        values.reverse();
        return false;
    }

    let mut successor = n - 1;
    while values[successor] >= values[pivot - 1] {
        successor -= 1;
    }
    values.swap(pivot - 1, successor);
    values[pivot..].reverse();
    true
}
