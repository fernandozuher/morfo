use std::collections::HashMap;
use std::hash::Hash;

/// The elements of `values` gathered by `key`: a map from each key to the
/// elements that produced it, each `Vec` in the input's own order.
///
/// ```
/// let groups = morfo::group_by([3, 1, 4, 1, 5, 9, 2, 6], |x| x % 2);
/// assert_eq!(groups[&0], vec![4, 2, 6]);
/// assert_eq!(groups[&1], vec![3, 1, 1, 5, 9]);
/// ```
///
/// The sibling of [`counter`](crate::counter): `counter` keeps how many,
/// `group_by` keeps which. std's route is a `HashMap` and the
/// `entry(k).or_default().push(x)` loop; `slice::chunk_by` groups
/// consecutive runs only, so on unsorted input one key comes back as
/// several groups.
///
/// `key` is called exactly once per element, with a reference to it:
///
/// ```
/// let mut calls = 0;
/// let groups = morfo::group_by(["ana", "bo", "cy", "dee"], |s| {
///     calls += 1;
///     s.len()
/// });
/// assert_eq!(calls, 4);
/// assert_eq!(groups[&2], vec!["bo", "cy"]);
/// assert_eq!(groups[&3], vec!["ana", "dee"]);
/// ```
///
/// The groups come in whatever order a `HashMap` gives, which varies
/// between runs; collect into a `BTreeMap` to read them by key. Empty
/// input gives an empty map:
///
/// ```
/// assert!(morfo::group_by(Vec::<i32>::new(), |x| *x).is_empty());
/// ```
///
/// O(n) expected, one hash per element.
///
/// See docs/modules/collections.md.
#[must_use]
pub fn group_by<T, K, I, F>(values: I, mut key: F) -> HashMap<K, Vec<T>>
where
    K: Eq + Hash,
    I: IntoIterator<Item = T>,
    F: FnMut(&T) -> K,
{
    let mut groups: HashMap<K, Vec<T>> = HashMap::new();
    for v in values {
        groups.entry(key(&v)).or_default().push(v);
    }
    groups
}
