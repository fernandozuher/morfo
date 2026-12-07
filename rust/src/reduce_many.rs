/// Runs every fold over an iterator in one pass, returning their results
/// as a tuple, positionally. Folds are given as alternating operation and
/// seed arguments, and each keeps its own accumulator type:
///
/// ```
/// let (sum, joined) = morfo::reduce_many!(
///     (1..=3),
///     |a, v: &i32| a + v, 0,
///     |a: String, v: &i32| a + &v.to_string(), String::new(),
/// );
/// ```
///
/// Consumes the iterator once. Empty input yields the seeds. Operations
/// take `&T`, so non-`Copy` elements need no `Clone` bound; naming the
/// type in the path (`i32::min(a, *v)`) lets the accumulator go
/// unannotated.
///
/// A macro rather than a function because Rust has no variadic generics,
/// so it is reached from the crate root instead of a module path. One arm
/// per arity, 2 through 8. See docs/modules/collections.md.
#[macro_export]
macro_rules! reduce_many {
    ($values:expr, $o1:expr, $s1:expr, $o2:expr, $s2:expr $(,)?) => {{
        let (mut a1, mut a2) = ($s1, $s2);
        for value in $values {
            a1 = $o1(a1, &value);
            a2 = $o2(a2, &value);
        }
        (a1, a2)
    }};
    ($values:expr, $o1:expr, $s1:expr, $o2:expr, $s2:expr, $o3:expr, $s3:expr $(,)?) => {{
        let (mut a1, mut a2, mut a3) = ($s1, $s2, $s3);
        for value in $values {
            a1 = $o1(a1, &value);
            a2 = $o2(a2, &value);
            a3 = $o3(a3, &value);
        }
        (a1, a2, a3)
    }};
    ($values:expr, $o1:expr, $s1:expr, $o2:expr, $s2:expr, $o3:expr, $s3:expr, $o4:expr, $s4:expr $(,)?) => {{
        let (mut a1, mut a2, mut a3, mut a4) = ($s1, $s2, $s3, $s4);
        for value in $values {
            a1 = $o1(a1, &value);
            a2 = $o2(a2, &value);
            a3 = $o3(a3, &value);
            a4 = $o4(a4, &value);
        }
        (a1, a2, a3, a4)
    }};
    ($values:expr, $o1:expr, $s1:expr, $o2:expr, $s2:expr, $o3:expr, $s3:expr, $o4:expr, $s4:expr, $o5:expr, $s5:expr $(,)?) => {{
        let (mut a1, mut a2, mut a3, mut a4, mut a5) = ($s1, $s2, $s3, $s4, $s5);
        for value in $values {
            a1 = $o1(a1, &value);
            a2 = $o2(a2, &value);
            a3 = $o3(a3, &value);
            a4 = $o4(a4, &value);
            a5 = $o5(a5, &value);
        }
        (a1, a2, a3, a4, a5)
    }};
    ($values:expr, $o1:expr, $s1:expr, $o2:expr, $s2:expr, $o3:expr, $s3:expr, $o4:expr, $s4:expr, $o5:expr, $s5:expr, $o6:expr, $s6:expr $(,)?) => {{
        let (mut a1, mut a2, mut a3, mut a4, mut a5, mut a6) = ($s1, $s2, $s3, $s4, $s5, $s6);
        for value in $values {
            a1 = $o1(a1, &value);
            a2 = $o2(a2, &value);
            a3 = $o3(a3, &value);
            a4 = $o4(a4, &value);
            a5 = $o5(a5, &value);
            a6 = $o6(a6, &value);
        }
        (a1, a2, a3, a4, a5, a6)
    }};
    ($values:expr, $o1:expr, $s1:expr, $o2:expr, $s2:expr, $o3:expr, $s3:expr, $o4:expr, $s4:expr, $o5:expr, $s5:expr, $o6:expr, $s6:expr, $o7:expr, $s7:expr $(,)?) => {{
        let (mut a1, mut a2, mut a3, mut a4, mut a5, mut a6, mut a7) =
            ($s1, $s2, $s3, $s4, $s5, $s6, $s7);
        for value in $values {
            a1 = $o1(a1, &value);
            a2 = $o2(a2, &value);
            a3 = $o3(a3, &value);
            a4 = $o4(a4, &value);
            a5 = $o5(a5, &value);
            a6 = $o6(a6, &value);
            a7 = $o7(a7, &value);
        }
        (a1, a2, a3, a4, a5, a6, a7)
    }};
    ($values:expr, $o1:expr, $s1:expr, $o2:expr, $s2:expr, $o3:expr, $s3:expr, $o4:expr, $s4:expr, $o5:expr, $s5:expr, $o6:expr, $s6:expr, $o7:expr, $s7:expr, $o8:expr, $s8:expr $(,)?) => {{
        let (mut a1, mut a2, mut a3, mut a4, mut a5, mut a6, mut a7, mut a8) =
            ($s1, $s2, $s3, $s4, $s5, $s6, $s7, $s8);
        for value in $values {
            a1 = $o1(a1, &value);
            a2 = $o2(a2, &value);
            a3 = $o3(a3, &value);
            a4 = $o4(a4, &value);
            a5 = $o5(a5, &value);
            a6 = $o6(a6, &value);
            a7 = $o7(a7, &value);
            a8 = $o8(a8, &value);
        }
        (a1, a2, a3, a4, a5, a6, a7, a8)
    }};
}
