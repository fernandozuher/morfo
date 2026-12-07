/// The integer types [`mod_pow`] works over — every primitive integer up
/// to 64 bits wide, signed and unsigned. `i128` and `u128` are left out:
/// a product of two residues is taken in `u128`, and there is no wider
/// primitive to take a 128-bit product in.
///
/// std has `pow`, `checked_pow` and `wrapping_pow`, none of them modular,
/// and no trait uniting the primitive integers, so morfo declares the
/// step per type via a macro, as it does for [`Integer`](crate::Integer).
///
/// Sealed: it cannot be implemented for a type of the caller's own.
///
/// ```compile_fail
/// #[derive(Clone, Copy)]
/// struct Mine;
/// impl morfo::ModPow for Mine {
///     fn mod_pow(base: Self, _: Self, _: Self) -> Self {
///         base
///     }
/// }
/// ```
pub trait ModPow: Copy + crate::sealed::Sealed {
    /// `base` raised to `exp`, modulo `modulus`. See [`mod_pow`].
    #[doc(hidden)]
    fn mod_pow(base: Self, exp: Self, modulus: Self) -> Self;
}

/// Square and multiply over a modulus already known to be at least 1 and
/// a base already reduced into `[0, m)`; every product is a `u128` of two
/// residues below 2⁶⁴, so none can overflow.
fn square_and_multiply(mut base: u128, mut exp: u128, m: u128) -> u128 {
    let mut result = 1 % m;
    while exp != 0 {
        if exp & 1 == 1 {
            result = result * base % m;
        }
        base = base * base % m;
        exp >>= 1;
    }
    result
}

macro_rules! impl_mod_pow_signed {
    ($($t:ty),+) => {
        $(impl ModPow for $t {
            fn mod_pow(base: Self, exp: Self, modulus: Self) -> Self {
                assert!(modulus >= 1, "mod_pow: modulus must be at least 1, got {modulus}");
                assert!(exp >= 0, "mod_pow: exp must not be negative, got {exp}");
                let m = modulus as u128;
                // rem_euclid, not %: a negative base lands in [0, m), so
                // mod_pow(-2, 3, 5) is 2 and not -3.
                let b = (base as i128).rem_euclid(m as i128) as u128;
                // The result is below modulus, which is a Self.
                square_and_multiply(b, exp as u128, m) as Self
            }
        })+
    };
}

impl_mod_pow_signed!(i8, i16, i32, i64, isize);

macro_rules! impl_mod_pow_unsigned {
    ($($t:ty),+) => {
        $(impl ModPow for $t {
            fn mod_pow(base: Self, exp: Self, modulus: Self) -> Self {
                assert!(modulus >= 1, "mod_pow: modulus must be at least 1, got {modulus}");
                let m = modulus as u128;
                square_and_multiply(base as u128 % m, exp as u128, m) as Self
            }
        })+
    };
}

impl_mod_pow_unsigned!(u8, u16, u32, u64, usize);

/// `base` raised to `exp`, modulo `modulus`, without ever building the
/// power: square and multiply, taking the remainder after every product.
///
/// ```
/// let ways = morfo::mod_pow(3i64, 200, 1_000_000_007);
/// assert_eq!(ways, 136_318_165);
/// ```
///
/// The result is always in `[0, modulus)`: a negative `base` is reduced
/// first, Python's answer rather than the sign `%` would keep.
///
/// ```
/// assert_eq!(morfo::mod_pow(-2i32, 3, 5), 2);
/// ```
///
/// `exp == 0` gives `1 % modulus`, so a modulus of 1 gives 0 for every
/// input:
///
/// ```
/// assert_eq!(morfo::mod_pow(7u32, 0, 5), 1);
/// assert_eq!(morfo::mod_pow(7u32, 0, 1), 0);
/// assert_eq!(morfo::mod_pow(-9i64, 13, 1), 0);
/// ```
///
/// Every product is taken in `u128`, so no modulus the type holds
/// overflows — a 64-bit one near 2⁶² as well as 10⁹+7, where the loop
/// written at the call site is right only while `modulus²` fits:
///
/// ```
/// let p: u64 = (1 << 62) - 57; // a prime
/// assert_eq!(morfo::mod_pow(2u64, 62, p), 57);
/// assert_eq!(morfo::mod_pow(3u64, 1000, p), 1_038_760_467_206_556_870);
/// assert_eq!(morfo::mod_pow(123_456_789u64, p - 1, p), 1); // Fermat
/// assert_eq!(morfo::mod_pow(5u64, 3, u64::MAX), 125);
/// ```
///
/// # Panics
///
/// When `modulus < 1`, and when `exp` is negative — a modular inverse,
/// Python's negative exponent, is not this operation:
///
/// ```should_panic
/// morfo::mod_pow(2i32, 3, 0);
/// ```
///
/// ```should_panic
/// morfo::mod_pow(2i32, -1, 5);
/// ```
///
/// O(log exp) multiplications, O(1) space. Implemented for every
/// primitive integer up to 64 bits; see [`ModPow`] for why `i128` and
/// `u128` are not.
///
/// See docs/modules/math.md.
#[must_use]
pub fn mod_pow<T: ModPow>(base: T, exp: T, modulus: T) -> T {
    T::mod_pow(base, exp, modulus)
}
