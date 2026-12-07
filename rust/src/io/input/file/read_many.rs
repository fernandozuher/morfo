use std::fmt::Debug;
use std::str::FromStr;

use super::read::read;

/// The tuples `read_many` can produce — one `read` per element, left to
/// right. Implemented for arities 2 through 8; Rust has no variadic
/// generics, the same bound that makes `reduce_many!` a macro.
pub trait ReadTuple {
    fn read_all() -> Self;
}

/// Reads consecutive whitespace-delimited tokens, one per tuple element,
/// and returns them as a destructurable tuple — the morfo spelling of
/// one scanf line. Same stream semantics as `read`, repeated left to
/// right; tokens may span lines.
///
/// ```no_run
/// let (x1, v1, x2, v2): (i32, i32, i32, i32) = morfo::read_many();
/// ```
pub fn read_many<T: ReadTuple>() -> T {
    T::read_all()
}

macro_rules! impl_read_tuple {
    ($($t:ident),+) => {
        impl<$($t),+> ReadTuple for ($($t,)+)
        where
            $($t: FromStr, $t::Err: Debug),+
        {
            fn read_all() -> Self {
                // Tuple expressions evaluate left to right, so the reads
                // happen in declaration order.
                ($(read::<$t>(),)+)
            }
        }
    };
}

impl_read_tuple!(A, B);
impl_read_tuple!(A, B, C);
impl_read_tuple!(A, B, C, D);
impl_read_tuple!(A, B, C, D, E);
impl_read_tuple!(A, B, C, D, E, F);
impl_read_tuple!(A, B, C, D, E, F, G);
impl_read_tuple!(A, B, C, D, E, F, G, H);
