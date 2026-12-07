use super::token::skip_token;

/// Reads and discards a single whitespace-delimited token, for input that
/// must be consumed from stdin but isn't otherwise needed.
///
/// ```no_run
/// morfo::skip_input();
/// ```
pub fn skip_input() {
    skip_token();
}

/// Reads and discards `n` whitespace-delimited tokens.
///
/// ```no_run
/// morfo::skip_input_n(3);
/// ```
pub fn skip_input_n(n: usize) {
    for _ in 0..n {
        skip_token();
    }
}
