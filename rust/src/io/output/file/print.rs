use std::fmt::{Display, Write};

/// Prints every element of `values` on one line, space-separated.
///
/// ```
/// morfo::print(&[1, 2, 3]);
/// ```
pub fn print<T: Display>(values: &[T]) {
    print_sep(values, " ");
}

/// `print` with an explicit separator instead of a space.
///
/// ```
/// morfo::print_sep(&[1, 2, 3], ", ");
/// ```
///
/// The line is built in one `String`, each element written straight into
/// it, and printed once: nothing is written until every element has been.
pub fn print_sep<T: Display>(values: &[T], sep: &str) {
    // Room for the separators and a character an element, the least the
    // line can take.
    let mut line = String::with_capacity(values.len() * (sep.len() + 1));
    for (i, v) in values.iter().enumerate() {
        if i > 0 {
            line.push_str(sep);
        }
        // As `to_string` does when an element's `Display` fails.
        write!(line, "{v}").expect("a Display implementation returned an error unexpectedly");
    }
    println!("{line}");
}
