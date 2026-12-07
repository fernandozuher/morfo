use std::collections::HashMap;
use std::hash::Hash;

/// Returns a frequency map of the values produced by `values`.
///
/// ```
/// let scores = [1, 2, 2, 3, 3, 3];
/// let counts = morfo::counter(scores);
/// assert_eq!(counts[&1], 1);
/// assert_eq!(counts[&2], 2);
/// assert_eq!(counts[&3], 3);
/// ```
///
/// Takes anything `IntoIterator`, so a slice needs `.iter().copied()` (or
/// `.cloned()`) to pass owned values in — this replaces a hand-written
/// `HashMap` with `.entry(v).or_insert(0)`, not `slice` iteration itself.
/// Empty input returns an empty map.
///
/// See docs/modules/collections.md.
#[must_use]
pub fn counter<T, I>(values: I) -> HashMap<T, usize>
where
    T: Eq + Hash,
    I: IntoIterator<Item = T>,
{
    let mut counts = HashMap::new();
    for v in values {
        *counts.entry(v).or_insert(0) += 1;
    }
    counts
}
