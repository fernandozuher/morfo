use std::io;

/// Reads and discards a full line, for input that must be consumed from
/// stdin but isn't otherwise needed.
///
/// Panics at end of input: skipping a line that is not there means the
/// input was shorter than the caller expected, which is the same mistake
/// reading one would be. A blank line is not a line here, as in every
/// port: it is passed over, so the next non-blank line is the one skipped.
///
/// ```no_run
/// morfo::skip_input_ln();
/// ```
pub fn skip_input_ln() {
    let mut line = String::new();

    loop {
        line.clear();

        let read = io::stdin()
            .read_line(&mut line)
            .expect("morfo: failed to read from stdin");

        if read == 0 {
            panic!("morfo: end of input while skipping a line");
        }
        if !line.trim().is_empty() {
            return;
        }
    }
}
