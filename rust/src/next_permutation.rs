/// Rearranges `values` in place into the next arrangement in
/// lexicographic order, reporting whether there was one.
///
/// ```
/// let mut arr = [1, 3, 2];
/// assert!(morfo::next_permutation(&mut arr));
/// assert_eq!(arr, [2, 1, 3]);
/// ```
///
/// std ships nothing here — `slice` has `sort`, `reverse` and `rotate_*`
/// but no permutation step, and the usual route is the external
/// `itertools` crate. C++ is the one port omitted, having
/// `std::ranges::next_permutation`; the rest all qualify.
///
/// When there is no next arrangement — the sequence is already
/// descending — it is left **wrapped around** to the ascending end and
/// the result is `false`, which is the contract `std::next_permutation`
/// has and what makes a do-while over every arrangement terminate:
///
/// ```
/// let mut arr = [1, 2, 3];
/// let mut seen = 1;
/// while morfo::next_permutation(&mut arr) {
///     seen += 1;
/// }
/// assert_eq!(seen, 6);
/// assert_eq!(arr, [1, 2, 3]);
/// ```
///
/// Ordering is `T`'s own [`Ord`]; a comparator arm is not offered.
/// Duplicates are handled — each distinct arrangement is walked once, so
/// `[1, 1, 2]` has three and not six. Empty and single-element slices
/// have no next arrangement: `false`, and the input is left alone.
///
/// ```
/// let mut arr = [1, 1, 2];
/// let mut seen = 1;
/// while morfo::next_permutation(&mut arr) {
///     seen += 1;
/// }
/// assert_eq!(seen, 3);
/// ```
///
/// Costs amortized O(1) swaps per call, O(n) worst case, and allocates
/// nothing — which is what it has over [`permutations`], the same
/// operation enumerated from the outside.
///
/// [`permutations`]: crate::permutations
///
/// See docs/modules/combinatorics.md.
pub fn next_permutation<T: Ord>(values: &mut [T]) -> bool {
    let n = values.len();
    if n < 2 {
        return false;
    }

    // The pivot is the last position whose element is smaller than its
    // successor; everything to its right is already descending, so it is
    // the only place the arrangement can grow.
    let mut pivot = n - 1;
    while pivot > 0 && values[pivot - 1] >= values[pivot] {
        pivot -= 1;
    }
    if pivot == 0 {
        values.reverse();
        return false;
    }

    let mut successor = n - 1;
    while values[successor] <= values[pivot - 1] {
        successor -= 1;
    }
    values.swap(pivot - 1, successor);
    values[pivot..].reverse();
    true
}
