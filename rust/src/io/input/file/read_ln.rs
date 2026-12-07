use std::fmt::Debug;
use std::str::FromStr;

use super::read_ln_iter::read_ln_iter;

/// Reads one line into a container.
///
/// ```no_run
/// let values: Vec<i32> = morfo::read_ln();
/// ```
pub fn read_ln<C, T>() -> C
where
    C: FromIterator<T>,
    T: FromStr,
    T::Err: Debug,
{
    read_ln_iter().collect()
}
