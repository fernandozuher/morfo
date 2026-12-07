use std::borrow::Borrow;
use std::collections::HashMap;
use std::hash::{BuildHasher, Hash};

/// Returns the value `m` holds for `key`, or `fallback` when it holds
/// none — one probe, and a stored zero, empty string or empty collection
/// comes back as itself rather than being mistaken for a miss.
///
/// ```
/// use std::collections::HashMap;
///
/// let mut goals = HashMap::new();
/// goals.insert("ana", 0);
/// assert_eq!(morfo::get_or(&goals, "ana", 7), 0);
/// assert_eq!(morfo::get_or(&goals, "bo", 7), 7);
/// ```
///
/// std has the correct answer already, but spells it in three calls —
/// `m.get(&key).copied().unwrap_or(fallback)`: one to probe, one to leave
/// the borrow behind, one for the default. That is what qualifies the
/// port; the JavaScript one is admitted for a wrong answer instead, since
/// `m.get(key) ?? fallback` replaces a stored `null`.
///
/// The map is only read — this is not `entry().or_insert()`. `fallback`
/// is an ordinary argument, so it is built whether or not the key is
/// there; pass `unwrap_or_else` work through `Option` directly when
/// building it is expensive.
///
/// The key is borrowed the way [`HashMap::get`] borrows it, so a
/// `HashMap<String, _>` is probed with a `&str`, and the value is cloned
/// rather than copied, so a `Vec` or a `String` value works too:
///
/// ```
/// use std::collections::HashMap;
///
/// let mut by_name: HashMap<String, Vec<i32>> = HashMap::new();
/// by_name.insert("ana".to_string(), vec![1, 2]);
/// assert_eq!(morfo::get_or(&by_name, "ana", Vec::new()), vec![1, 2]);
/// assert_eq!(morfo::get_or(&by_name, "bo", Vec::new()), Vec::<i32>::new());
/// ```
///
/// See docs/modules/collections.md.
#[must_use]
pub fn get_or<K, Q, V, S>(m: &HashMap<K, V, S>, key: &Q, fallback: V) -> V
where
    K: Eq + Hash + Borrow<Q>,
    Q: Eq + Hash + ?Sized,
    V: Clone,
    S: BuildHasher,
{
    m.get(key).cloned().unwrap_or(fallback)
}
