use std::fmt::Debug;
use std::str::FromStr;

use super::read_iter::read_iter;
use super::token::read_token;

/// Reads a single whitespace-delimited value from stdin.
///
/// ```no_run
/// let n: i32 = morfo::read();
/// ```
pub fn read<T>() -> T
where
    T: FromStr,
    T::Err: Debug,
{
    read_token()
}

/// Reads `n` values into a container.
///
/// ```no_run
/// let values: Vec<i32> = morfo::read_n(5);
/// ```
pub fn read_n<C, T>(n: usize) -> C
where
    C: FromIterator<T>,
    T: FromStr,
    T::Err: Debug,
{
    read_iter(n).collect()
}
