use crate::integer::Integer;

/// Folds the greatest common divisor over `values` — integers std has
/// no gcd for under any name (the usual route is the external `num`
/// crate, which a stdlib companion exists to make unnecessary).
///
/// ```
/// let gcd_of_b = morfo::gcd([-4i32, 6, 10]);
/// assert_eq!(gcd_of_b, 2);
/// assert_eq!(morfo::gcd(Vec::<i32>::new()), 0);
/// ```
///
/// Empty input gives 0, the fold's identity (gcd(0, x) = x). The result
/// is never negative — except for the one value with no non-negative
/// absolute, MIN, which wraps to itself. Takes anything `IntoIterator`,
/// so a borrowed slice needs `.iter().copied()`, same as `counter`.
///
/// Returns at the first prefix whose gcd is 1, since nothing divides 1
/// but itself and no later element can change the answer. A lazy
/// iterator is therefore left part-consumed, exactly as [`lcm`](crate::lcm)'s zero
/// short-circuit already leaves it.
///
/// ```
/// let mut it = [6i32, 35, 100].into_iter();
/// assert_eq!(morfo::gcd(&mut it), 1);
/// ```
///
/// See docs/modules/math.md.
#[must_use]
pub fn gcd<T, I>(values: I) -> T
where
    T: Integer,
    I: IntoIterator<Item = T>,
{
    let mut acc = T::ZERO;
    for v in values {
        acc = T::gcd2(acc, v);
        if acc.is_one() {
            return T::ONE;
        }
    }
    acc
}
