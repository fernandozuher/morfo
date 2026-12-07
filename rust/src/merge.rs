/// Two sequences **already sorted ascending**, merged into one sorted
/// `Vec` in O(n + m), without sorting again.
///
/// ```
/// assert_eq!(morfo::merge([1, 4, 6], [2, 3, 5]), vec![1, 2, 3, 4, 5, 6]);
/// assert_eq!(morfo::merge(Vec::<i32>::new(), [1, 2]), vec![1, 2]);
/// assert!(morfo::merge(Vec::<i32>::new(), Vec::new()).is_empty());
/// ```
///
/// std has no merge: the idiom is to chain the two, collect and sort,
/// O((n + m) log (n + m)) for a linear job. `itertools::merge` is the
/// crate route.
///
/// **Stable**: of two equal elements, the one from `a` comes first, as
/// C++'s `std::merge` does. Ordering is the element's own `Ord`.
///
/// ```
/// use std::cmp::Ordering;
///
/// // A score that compares by points alone, so two can tie.
/// #[derive(Debug, PartialEq, Eq)]
/// struct Score(u32, &'static str);
/// impl Ord for Score {
///     fn cmp(&self, other: &Self) -> Ordering { self.0.cmp(&other.0) }
/// }
/// impl PartialOrd for Score {
///     fn partial_cmp(&self, other: &Self) -> Option<Ordering> { Some(self.cmp(other)) }
/// }
///
/// let a = [Score(1, "a1"), Score(2, "a2")];
/// let b = [Score(1, "b1"), Score(2, "b2")];
/// let names: Vec<_> = morfo::merge(a, b).into_iter().map(|s| s.1).collect();
/// assert_eq!(names, ["a1", "b1", "a2", "b2"]);
/// ```
///
/// Both inputs are taken by value through `IntoIterator`, so borrowed
/// slices pass `.iter()` — the result then holds references — or
/// `.iter().copied()`, and stay as they were. Unsorted input gives an
/// unspecified order, never a panic.
///
/// ```
/// let arr = vec![1, 4, 6];
/// let other = vec![2, 3, 5];
/// assert_eq!(morfo::merge(arr.iter().copied(), other.iter().copied()), [1, 2, 3, 4, 5, 6]);
/// assert_eq!(arr, [1, 4, 6]);
/// ```
///
/// O(n + m) comparisons; O(n + m) space for the result.
///
/// See docs/modules/collections.md.
#[must_use = "returns a new Vec, and leaves what it was given as it was"]
pub fn merge<T, A, B>(a: A, b: B) -> Vec<T>
where
    T: Ord,
    A: IntoIterator<Item = T>,
    B: IntoIterator<Item = T>,
{
    let mut a = a.into_iter().peekable();
    let mut b = b.into_iter().peekable();
    let mut merged = Vec::with_capacity(a.size_hint().0 + b.size_hint().0);
    loop {
        // Take from b only when it is strictly smaller, so ties go to a.
        let next = match (a.peek(), b.peek()) {
            (Some(x), Some(y)) if y < x => b.next(),
            (Some(_), _) => a.next(),
            (None, Some(_)) => b.next(),
            (None, None) => break,
        };
        merged.extend(next);
    }
    merged
}
