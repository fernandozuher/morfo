/// Two sequences paired element by element **until the longer one ends**,
/// the shorter side filled with `fill`.
///
/// ```
/// let pairs = morfo::zip_longest([1, 2, 3], [4, 5], 0);
/// assert_eq!(pairs, vec![(1, 4), (2, 5), (3, 0)]);
/// assert_eq!(morfo::zip_longest([1], [4, 5], 0), vec![(1, 4), (0, 5)]);
/// assert!(morfo::zip_longest(Vec::<i32>::new(), Vec::new(), 0).is_empty());
/// ```
///
/// `Iterator::zip` stops at the shorter one, and std has nothing that
/// pads; `itertools::zip_longest` is the crate route, and hands back an
/// `EitherOrBoth` per element for the caller to match on.
///
/// One `T` for both sides and the fill, so each pair is a plain
/// `(T, T)` with no `Option` in it. `fill` is cloned once per missing
/// element. Both inputs are taken by value through `IntoIterator`, so
/// borrowed slices pass `.iter().copied()` (or `.cloned()`) and stay as
/// they were.
///
/// ```
/// let words = vec!["a".to_string(), "b".to_string()];
/// let more = vec!["x".to_string()];
/// let pairs = morfo::zip_longest(words.iter().cloned(), more.iter().cloned(), "-".to_string());
/// assert_eq!(pairs[1], ("b".to_string(), "-".to_string()));
/// ```
///
/// O(max(n, m)).
///
/// See docs/modules/collections.md.
#[must_use]
pub fn zip_longest<T, A, B>(a: A, b: B, fill: T) -> Vec<(T, T)>
where
    T: Clone,
    A: IntoIterator<Item = T>,
    B: IntoIterator<Item = T>,
{
    // Fused: once a side has ended, nothing it might yield afterwards counts, which
    // an Iterator is free to do.
    let mut a = a.into_iter().fuse();
    let mut b = b.into_iter().fuse();
    let mut pairs = Vec::with_capacity(a.size_hint().0.max(b.size_hint().0));
    loop {
        let pair = match (a.next(), b.next()) {
            (Some(x), Some(y)) => (x, y),
            (Some(x), None) => (x, fill.clone()),
            (None, Some(y)) => (fill.clone(), y),
            (None, None) => break,
        };
        pairs.push(pair);
    }
    pairs
}
