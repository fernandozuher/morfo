use crate::integer::Integer;

/// Folds the least common multiple over `values` — the counterpart to
/// [`gcd`](crate::gcd), which std also lacks.
///
/// ```
/// let lcm_of_a = morfo::lcm([2i32, 6, 8]);
/// assert_eq!(lcm_of_a, 24);
/// assert_eq!(morfo::lcm(Vec::<i32>::new()), 1);
/// assert_eq!(morfo::lcm([3i32, 0]), 0);
/// ```
///
/// Empty input gives 1, the fold's identity (lcm(1, x) = x); any 0 in
/// `values` makes the result 0. Each step divides by the gcd before
/// multiplying (a / g * b), keeping the intermediate as small as the
/// math allows — but a true lcm outside the element type wraps
/// (`wrapping_mul`), the stance every port's lcm shares. Takes anything
/// `IntoIterator`, so a borrowed slice needs `.iter().copied()`.
///
/// See docs/modules/math.md.
#[must_use]
pub fn lcm<T, I>(values: I) -> T
where
    T: Integer,
    I: IntoIterator<Item = T>,
{
    let mut acc = T::ONE;
    for v in values {
        if v.is_zero() {
            return T::ZERO;
        }
        acc = T::lcm2(acc, v);
    }
    acc
}
