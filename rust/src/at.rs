/// Returns the element of `values` at `index`, where a negative index
/// counts from the end: -1 is the last element, `-values.len()` the first.
///
/// ```
/// let scores = [10, 20, 30];
/// assert_eq!(morfo::at(&scores, -1), &30);
/// assert_eq!(morfo::at(&scores, -3), &10);
/// ```
///
/// # Panics
///
/// When the index does not land inside the slice, as `values[i]` does —
/// this replaces that expression rather than [`slice::get`], so it
/// returns `&T` and not `Option<&T>`; reach for `get` when a miss is
/// expected. What it has over `values[values.len() - 1]` is that the
/// length is not restated, and that an empty slice reports the index asked
/// for instead of `usize::MAX` after the subtraction wraps.
///
/// See docs/modules/collections.md.
#[must_use]
pub fn at<T>(values: &[T], index: isize) -> &T {
    // In usize: the length of a slice of zero-sized values can pass isize::MAX.
    let len = values.len();
    let resolved = if index < 0 {
        len.checked_sub(index.unsigned_abs())
    } else {
        Some(index as usize)
    };
    match resolved {
        Some(i) if i < len => &values[i],
        _ => panic!("morfo::at: index {index} out of range for length {len}"),
    }
}
