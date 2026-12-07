/// The smallest and the largest element together, in **one** pass, or
/// `None` for an empty input, as [`Iterator::min`] gives.
///
/// ```
/// let (lo, hi) = morfo::minmax([3, 1, 2]).unwrap();
/// assert_eq!((lo, hi), (1, 3));
/// assert_eq!(morfo::minmax(Vec::<i32>::new()), None);
/// assert_eq!(morfo::minmax([7]), Some((7, 7)));
/// ```
///
/// Ties go to the **first** of the equal smallest and the **first** of
/// the equal largest. `Iterator::min` agrees on the smallest, but
/// `Iterator::max` gives the *last* of the equal largest, as C++'s
/// `minmax` does:
///
/// ```
/// use std::cmp::Ordering;
///
/// // A score that compares by points alone, so two players can tie.
/// #[derive(Clone, Debug, PartialEq, Eq)]
/// struct Score(u32, &'static str);
/// impl Ord for Score {
///     fn cmp(&self, other: &Self) -> Ordering { self.0.cmp(&other.0) }
/// }
/// impl PartialOrd for Score {
///     fn partial_cmp(&self, other: &Self) -> Option<Ordering> { Some(self.cmp(other)) }
/// }
///
/// let scores = [Score(3, "ana"), Score(1, "bo"), Score(3, "cy"), Score(1, "dee")];
/// let (lo, hi) = morfo::minmax(scores).unwrap();
/// assert_eq!((lo.1, hi.1), ("bo", "ana"));
/// ```
///
/// One pass, so it takes a once-only source — an iterator — which
/// `min()` then `max()` cannot, the second call finding it spent:
///
/// ```
/// let mut lines = "4 8 1 6".split(' ').map(|t| t.parse::<i32>().unwrap());
/// assert_eq!(morfo::minmax(&mut lines), Some((1, 8)));
/// ```
///
/// `T: Clone` beside `T: Ord`, which the design doc's signature leaves
/// out: a one-element input hands back that element as both the minimum
/// and the maximum, which takes one clone. It is the only clone made,
/// and a borrowed slice passed as `.iter()` yields references, which
/// clone for free.
///
/// O(n) comparisons, O(1) space.
///
/// See docs/modules/math.md.
#[must_use]
pub fn minmax<T, I>(values: I) -> Option<(T, T)>
where
    T: Ord + Clone,
    I: IntoIterator<Item = T>,
{
    let mut values = values.into_iter();
    let first = values.next()?;
    let mut lo = first.clone();
    let mut hi = first;
    for v in values {
        // Strict comparisons keep the first of each tie; v below lo can
        // never also be above hi, since lo <= hi.
        if v < lo {
            lo = v;
        } else if v > hi {
            hi = v;
        }
    }
    Some((lo, hi))
}
