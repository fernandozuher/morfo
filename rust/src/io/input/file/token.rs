use std::cell::Cell;
use std::fmt::Debug;
use std::io::{self, BufRead, ErrorKind};
use std::str::FromStr;

thread_local! {
    /// Where a token is collected, kept from one read to the next so that a
    /// token costs no allocation of its own.
    static TOKEN: Cell<Vec<u8>> = const { Cell::new(Vec::new()) };
}

/// The bytes that end a token: the space, the tab and the two of a line
/// ending. Nothing else does, so a form feed or a no-break space is part of
/// a token.
fn is_space(byte: u8) -> bool {
    matches!(byte, b' ' | b'\t' | b'\r' | b'\n')
}

/// What stdin has buffered, refilled when that is empty: an empty block is
/// the end of input. Asked once per turn of a loop, since at a terminal a
/// second read after the end would wait for more.
macro_rules! block {
    ($input:expr) => {
        match $input.fill_buf() {
            Ok(block) => block,
            Err(e) if e.kind() == ErrorKind::Interrupted => continue,
            Err(e) => panic!("morfo: failed to read from stdin: {e}"),
        }
    };
}

/// Collects the next whitespace-delimited token of stdin into `token`, with
/// the one byte that ends it consumed. `token` is left empty at end of input.
///
/// The lock is taken once for the token and stdin's own buffer is scanned a
/// block at a time; it is not held when this returns, so whatever parses
/// the token may read stdin itself.
fn collect_token(token: &mut Vec<u8>) {
    token.clear();
    let mut input = io::stdin().lock();
    loop {
        let block = block!(input);
        if block.is_empty() {
            return;
        }
        match block.iter().position(|&byte| !is_space(byte)) {
            Some(start) => {
                input.consume(start);
                break;
            }
            None => {
                let all = block.len();
                input.consume(all);
            }
        }
    }
    loop {
        let block = block!(input);
        match block.iter().position(|&byte| is_space(byte)) {
            Some(end) => {
                token.extend_from_slice(&block[..end]);
                input.consume(end + 1);
                return;
            }
            None if block.is_empty() => return,
            None => {
                token.extend_from_slice(block);
                let all = block.len();
                input.consume(all);
            }
        }
    }
}

/// Hands the next whitespace-delimited token of stdin to `use_token`,
/// panicking at end of input and on a token that is not UTF-8.
///
/// Every reader goes through here, so all report the same thing.
pub(super) fn with_next_token<R>(use_token: impl FnOnce(&str) -> R) -> R {
    // Taken out of the cell while in use: `use_token` is the caller's code.
    let mut bytes = TOKEN.take();
    collect_token(&mut bytes);
    if bytes.is_empty() {
        panic!("morfo: end of input while reading a token");
    }
    let result = match std::str::from_utf8(&bytes) {
        Ok(token) => use_token(token),
        Err(_) => panic!(
            "morfo: cannot read {:?}: the token is not UTF-8",
            String::from_utf8_lossy(&bytes)
        ),
    };
    TOKEN.set(bytes);
    result
}

/// Reads and discards the next token.
pub(super) fn skip_token() {
    with_next_token(|_| ());
}

/// Reads the next token as `T`.
pub(super) fn read_token<T>() -> T
where
    T: FromStr,
    T::Err: Debug,
{
    with_next_token(parse_token)
}

/// Parses one token as `T`, panicking with the token in the message.
///
/// `from_str` is the grammar of a numeric token (docs/modules/io-input.md) in
/// every case but one: it answers infinity for a decimal number past the
/// largest `f64` or `f32`, where an integer past its own range is an error.
/// That one is checked here.
pub(super) fn parse_token<T>(token: &str) -> T
where
    T: FromStr,
    T::Err: Debug,
{
    let value = token.parse().unwrap_or_else(|e| {
        panic!(
            "morfo: cannot parse {token:?} as {}: {e:?}",
            std::any::type_name::<T>()
        )
    });
    if is_past_the_largest::<T>(token) {
        panic!(
            "morfo: cannot parse {token:?} as {}: out of range",
            std::any::type_name::<T>()
        );
    }
    value
}

/// Whether `T` is `f64` or `f32` and `token` a decimal number past its
/// largest value.
///
/// `T` is only `FromStr`: its value cannot be asked whether it is infinite,
/// and `TypeId` would put a `'static` bound on every reader. The name of the
/// type tells the two apart instead, and is a constant where this is
/// compiled for any other type. tests/numeric_tokens.rs holds it to that.
fn is_past_the_largest<T>(token: &str) -> bool {
    let name = std::any::type_name::<T>();
    let (double, single) = (name == "f64", name == "f32");
    if !double && !single {
        return false;
    }
    // Fewer than 39 bytes and no exponent is under 1e38, and `f32::MAX` is
    // 3.4e38: nearly every token leaves here. So do `inf` and `infinity`.
    if token.len() < 39 && !token.bytes().any(|b| b | 0x20 == b'e') {
        return false;
    }
    if double {
        token.parse::<f64>().is_ok_and(f64::is_infinite)
    } else {
        token.parse::<f32>().is_ok_and(f32::is_infinite)
    }
}
