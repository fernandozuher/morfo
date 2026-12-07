/// The integer types `gcd` and `lcm` fold over — std has no gcd under
/// any name, and no trait uniting the primitive integers, so morfo
/// declares the steps per type via a macro. Floats are excluded:
/// divisibility is an integer notion.
///
/// Sealed: it is implemented for the twelve primitive integers and cannot
/// be for a type of the caller's own. Its steps are `gcd` and `lcm`'s, not
/// the crate's API.
///
/// ```compile_fail
/// #[derive(Clone, Copy)]
/// struct Mine;
/// impl morfo::Integer for Mine {}
/// ```
pub trait Integer: Copy + crate::sealed::Sealed {
    #[doc(hidden)]
    const ZERO: Self;
    #[doc(hidden)]
    const ONE: Self;
    #[doc(hidden)]
    fn gcd2(a: Self, b: Self) -> Self;
    #[doc(hidden)]
    fn lcm2(a: Self, b: Self) -> Self;
    #[doc(hidden)]
    fn is_zero(self) -> bool;
    #[doc(hidden)]
    fn is_one(self) -> bool;
}

macro_rules! impl_integer {
    ($($t:ty),+) => {
        $(impl Integer for $t {
            const ZERO: Self = 0;
            const ONE: Self = 1;

            fn gcd2(mut a: Self, mut b: Self) -> Self {
                while b != 0 {
                    // MIN % -1 panics ("remainder with overflow") even
                    // though the mathematical remainder is 0, so supply
                    // the 0 directly rather than reaching the operator.
                    let r = if b == -1 { 0 } else { a % b };
                    (a, b) = (b, r);
                }
                // wrapping_abs: the one value with no non-negative
                // absolute, MIN, stays MIN rather than panicking,
                // matching the wrapping stance the module doc fixes for
                // lcm overflow.
                a.wrapping_abs()
            }

            fn lcm2(a: Self, b: Self) -> Self {
                if a == 0 || b == 0 {
                    return 0;
                }
                (a / Self::gcd2(a, b)).wrapping_mul(b).wrapping_abs()
            }

            fn is_zero(self) -> bool {
                self == 0
            }

            fn is_one(self) -> bool {
                self == 1
            }
        })+
    };
}

impl_integer!(i8, i16, i32, i64, i128, isize);

macro_rules! impl_integer_unsigned {
    ($($t:ty),+) => {
        $(impl Integer for $t {
            const ZERO: Self = 0;
            const ONE: Self = 1;

            fn gcd2(mut a: Self, mut b: Self) -> Self {
                while b != 0 {
                    (a, b) = (b, a % b);
                }
                a
            }

            fn lcm2(a: Self, b: Self) -> Self {
                if a == 0 || b == 0 {
                    return 0;
                }
                (a / Self::gcd2(a, b)).wrapping_mul(b)
            }

            fn is_zero(self) -> bool {
                self == 0
            }

            fn is_one(self) -> bool {
                self == 1
            }
        })+
    };
}

impl_integer_unsigned!(u8, u16, u32, u64, u128, usize);
