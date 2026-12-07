use std::fmt::Debug;
use std::io;
use std::str::FromStr;

use super::token::parse_token;

/// Reads one line and parses every whitespace-delimited token as `T`.
///
/// Despite the name this is not lazy: the line is read and every token
/// parsed before the iterator is returned, because the iterator cannot
/// borrow the local `String` the line lives in. The name is kept for
/// symmetry with [`read_iter`](super::read_iter::read_iter), which is
/// lazy.
///
/// Panics at end of input, and on a token that does not parse as `T` —
/// naming the token, rather than the bare `Debug` of `T::Err` an
/// `unwrap()` would print.
///
/// ```no_run
/// let sum: i32 = morfo::read_ln_iter::<i32>().sum();
/// ```
pub fn read_ln_iter<T>() -> impl Iterator<Item = T>
where
    T: FromStr,
    T::Err: Debug,
{
    let mut line = String::new();

    // A blank line is not a line here, as in every port: the reader skips
    // leading whitespace, newlines included, before collecting.
    loop {
        line.clear();

        let read = io::stdin()
            .read_line(&mut line)
            .expect("morfo: failed to read from stdin");

        if read == 0 {
            panic!("morfo: end of input while reading a line");
        }
        if !line.trim().is_empty() {
            break;
        }
    }

    let values: Vec<T> = line.split_whitespace().map(parse_token).collect();

    values.into_iter()
}
