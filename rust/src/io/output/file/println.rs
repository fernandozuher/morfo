use std::fmt::Display;
use std::io::{self, BufWriter, Write};

/// How much output accumulates before a write reaches stdout. Rust's
/// stdout is a `LineWriter`, so `std::println!` flushes at every newline —
/// one write(2) syscall per line, 20 000 of them for a 20 000-line answer,
/// against 27 for the same output through this buffer.
const BUFFER_SIZE: usize = 1 << 16;

/// Prints each element of `values` on its own line.
///
/// Takes anything iterable, not just a slice, so an adaptor chain prints
/// without being collected first.
///
/// Buffers and flushes before returning — within the call, so nothing
/// stays buffered past it and lands out of order with the caller's own
/// printing. Holds the stdout lock for the whole call, so a `print!` from
/// another thread cannot interleave mid-run.
///
/// ```
/// let player = [1, 2, 3];
/// morfo::println(&player);
/// morfo::println(player.iter().map(|score| score + 1));
/// ```
///
/// # Panics
///
/// When a write to stdout fails, as `std::println!` does.
pub fn println<I>(values: I)
where
    I: IntoIterator,
    I::Item: Display,
{
    let stdout = io::stdout();
    let mut out = BufWriter::with_capacity(BUFFER_SIZE, stdout.lock());

    for v in values {
        writeln!(out, "{v}").expect("morfo: failed to write to stdout");
    }

    // Explicit, because BufWriter's own Drop discards the error.
    out.flush().expect("morfo: failed to write to stdout");
}
