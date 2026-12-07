/// Returns the first non-None argument.
///
/// Pure null-coalescing: zero, empty strings, and false are all valid values.
/// A zero or empty string won't trigger the fallback.
///
/// # Examples
///
/// ```
/// use morfo::or_if_none;
///
/// assert_eq!(or_if_none(&[None, Some(0), Some(10)]), Some(0));
/// assert_eq!(or_if_none(&[None, None, Some(42)]), Some(42));
/// ```
#[must_use]
pub fn or_if_none<T: Clone>(values: &[Option<T>]) -> Option<T> {
    for v in values {
        if v.is_some() {
            return v.clone();
        }
    }
    // Every element was None, so the last one is too — and an empty
    // slice has no last element to reach for.
    None
}

/// Returns the first truthy argument, where falsy is: false, 0, empty string,
/// empty collections, and None.
///
/// # Examples
///
/// ```
/// use morfo::or_if_falsy;
///
/// assert_eq!(or_if_falsy(&[0, 10]), 10);
/// assert_eq!(or_if_falsy(&["", "default"]), "default");
/// ```
#[must_use]
pub fn or_if_falsy<T: Clone + Default + PartialEq>(values: &[T]) -> T {
    // Built once, not once per element: T::default() is loop-invariant,
    // and for a T whose Default allocates it was one allocation per
    // comparison.
    let default = T::default();
    for v in values {
        if v != &default {
            return v.clone();
        }
    }
    // None of them differs from the default, but two falsy values need not be the
    // same value (-0.0 and 0.0): the caller's last is the answer, as the doc says.
    values.last().cloned().unwrap_or(default)
}
