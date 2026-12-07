use std::fmt::Debug;
use std::str::FromStr;

use super::token::read_token;

/// Lazily reads `n` values from stdin.
///
/// ```no_run
/// let values: Vec<i32> = morfo::read_iter::<i32>(5).collect();
/// ```
pub fn read_iter<T>(n: usize) -> impl Iterator<Item = T>
where
    T: FromStr,
    T::Err: Debug,
{
    (0..n).map(|_| read_token())
}
