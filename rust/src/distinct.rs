use std::collections::HashSet;
use std::hash::Hash;

/// Every duplicate removed, wherever it sits, keeping the **first**
/// occurrence of each value in the input's own order.
///
/// ```
/// assert_eq!(morfo::distinct([1, 2, 1, 1, 3]), vec![1, 2, 3]);
/// assert_eq!(morfo::distinct([3, 1, 3, 2, 1]), vec![3, 1, 2]);
/// ```
///
/// The order-preserving counterpart of `Vec::dedup`, which only merges
/// neighbours. std's route is a `HashSet` written by hand inside
/// `retain`; sorting and then calling `dedup` answers another question,
/// since the result comes back sorted.
///
/// Returns a new `Vec`; the input is taken by value through
/// `IntoIterator`, so a borrowed slice passes `.iter().copied()` (or
/// `.cloned()`) and stays as it was. Sameness is `Eq` and `Hash`. A
/// value is cloned once, into the seen-set, the first time it appears.
///
/// ```
/// let words = vec!["b", "a", "b", "c", "a"];
/// assert_eq!(morfo::distinct(words.iter().copied()), vec!["b", "a", "c"]);
/// assert_eq!(words.len(), 5);
/// ```
///
/// Empty input gives an empty `Vec`:
///
/// ```
/// assert!(morfo::distinct(Vec::<i32>::new()).is_empty());
/// ```
///
/// O(n) expected, one hash set.
///
/// See docs/modules/collections.md.
#[must_use = "returns a new Vec, and leaves what it was given as it was"]
pub fn distinct<T, I>(values: I) -> Vec<T>
where
    T: Eq + Hash + Clone,
    I: IntoIterator<Item = T>,
{
    let values = values.into_iter();
    let (lower, _) = values.size_hint();
    let mut seen = HashSet::with_capacity(lower);
    let mut kept = Vec::with_capacity(lower);
    for v in values {
        // Asked first, then inserted: a value is hashed twice the first
        // time it appears, and cloned that once. `seen.insert(v.clone())`
        // alone would hash once and clone every duplicate too.
        if !seen.contains(&v) {
            seen.insert(v.clone());
            kept.push(v);
        }
    }
    kept
}
