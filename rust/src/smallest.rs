/// The `k` smallest elements, **sorted ascending** — the top of a ranking
/// without sorting the rest.
///
/// ```
/// assert_eq!(morfo::smallest(&[7, 2, 9, 4, 1], 3), vec![1, 2, 4]);
/// ```
///
/// std spells the fast version as two calls written out at the call
/// site, `select_nth_unstable` and then `sort_unstable` of the prefix,
/// on a copy the caller makes first; the short route sorts the whole
/// slice and truncates, O(n log n). This is the two calls, on a copy.
///
/// `k >= values.len()` gives every element, sorted — Python's
/// `heapq.nsmallest` and Ruby's `min(k)` answer, not a panic; `k == 0`
/// gives an empty `Vec`. `k` is a `usize`, so the doc's negative `k`
/// cannot be written.
///
/// ```
/// assert_eq!(morfo::smallest(&[3, 1, 2], 10), vec![1, 2, 3]);
/// assert!(morfo::smallest(&[3, 1, 2], 0).is_empty());
/// assert!(morfo::smallest::<i32>(&[], 2).is_empty());
/// ```
///
/// The input is never modified: the selection runs on a clone of it.
/// Which of several equal elements at the boundary is kept is
/// unspecified.
///
/// ```
/// let arr = vec![5, 1, 4];
/// assert_eq!(morfo::smallest(&arr, 2), [1, 4]);
/// assert_eq!(arr, [5, 1, 4]);
/// ```
///
/// O(n + k log k) on average; O(n) space for the copy.
///
/// See docs/modules/collections.md.
#[must_use = "returns a new Vec, and leaves the slice as it was"]
pub fn smallest<T: Ord + Clone>(values: &[T], k: usize) -> Vec<T> {
    let mut copy = values.to_vec();
    if k < copy.len() {
        copy.select_nth_unstable(k);
        copy.truncate(k);
    }
    copy.sort_unstable();
    copy
}

/// The `k` largest elements, **sorted descending** — [`smallest`] from
/// the other end, as `heapq.nlargest` and Ruby's `max(k)` give them.
///
/// ```
/// assert_eq!(morfo::largest(&[7, 2, 9, 4, 1], 3), vec![9, 7, 4]);
/// assert_eq!(morfo::largest(&[3, 1, 2], 10), vec![3, 2, 1]);
/// assert!(morfo::largest(&[3, 1, 2], 0).is_empty());
/// ```
///
/// The same contract as [`smallest`]: `k` past the length gives every
/// element, the input is never modified, ties at the boundary are kept
/// unspecified. O(n + k log k) on average; O(n) space for the copy.
///
/// See docs/modules/collections.md.
#[must_use = "returns a new Vec, and leaves the slice as it was"]
pub fn largest<T: Ord + Clone>(values: &[T], k: usize) -> Vec<T> {
    let mut copy = values.to_vec();
    if k < copy.len() {
        copy.select_nth_unstable_by(k, |x, y| y.cmp(x));
        copy.truncate(k);
    }
    copy.sort_unstable_by(|x, y| y.cmp(x));
    copy
}
