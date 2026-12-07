//! or_if_none and or_if_falsy over the types docs/modules/nullish.md names, the empty slice,
//! and "returns its last argument" where two falsy values are not the same value.

mod support;

use morfo::{or_if_falsy, or_if_none};
use std::cell::Cell;
use support::counting::{self, Counted};

#[test]
fn or_if_none_returns_the_first_some_even_if_it_is_a_zero_value() {
    assert_eq!(or_if_none(&[None, Some(0), Some(10)]), Some(0));
    assert_eq!(or_if_none(&[Some(""), Some("x")]), Some(""));
    assert_eq!(or_if_none(&[None, Some(false), Some(true)]), Some(false));
    assert_eq!(or_if_none(&[None, Some(Vec::<i32>::new())]), Some(vec![]));
}

#[test]
fn or_if_none_of_only_none_is_none() {
    assert_eq!(or_if_none::<i32>(&[None]), None);
    assert_eq!(or_if_none::<i32>(&[None, None]), None);
}

#[test]
fn or_if_none_of_an_empty_slice_is_none() {
    assert_eq!(or_if_none::<i32>(&[]), None);
    assert_eq!(or_if_none::<String>(&[]), None);
}

#[test]
fn or_if_none_of_non_copy_values() {
    let values = [None, Some("kept".to_string()), Some("later".to_string())];
    assert_eq!(or_if_none(&values), Some("kept".to_string()));
    assert_eq!(values[1].as_deref(), Some("kept"));
}

#[test]
fn or_if_none_treats_an_inner_none_as_a_value() {
    let values: [Option<Option<i32>>; 2] = [Some(None), Some(Some(1))];
    assert_eq!(or_if_none(&values), Some(None));
}

#[test]
fn or_if_none_clones_only_what_it_returns() {
    let values = [None, Some(Counted(1)), Some(Counted(2))];
    counting::reset();
    assert_eq!(or_if_none(&values).unwrap().0, 1);
    assert_eq!(counting::clones(), 1);
}

#[test]
fn or_if_falsy_passes_over_every_default_value() {
    assert_eq!(or_if_falsy(&[0, 0, 7, 8]), 7);
    assert_eq!(or_if_falsy(&[0.0, -0.0, 2.5]), 2.5);
    assert!(or_if_falsy(&[false, true, false]));
    assert_eq!(or_if_falsy(&["", "x", "y"]), "x");
    assert_eq!(or_if_falsy(&[String::new(), "x".to_string()]), "x");
    assert_eq!(or_if_falsy(&[vec![], vec![1]]), vec![1]);
    assert_eq!(or_if_falsy(&['\0', 'a']), 'a');
    assert_eq!(or_if_falsy(&[None, Some(1)]), Some(1));
    assert_eq!(or_if_falsy(&[(0, 0), (0, 1)]), (0, 1));
    assert_eq!(or_if_falsy(&[0u8, 1]), 1);
    assert_eq!(or_if_falsy(&[0i128, 1]), 1);
}

#[test]
fn or_if_falsy_returns_the_first_truthy_value() {
    assert_eq!(or_if_falsy(&[3, 0, 5]), 3);
    assert_eq!(or_if_falsy(&["a", "", "b"]), "a");
}

#[test]
fn or_if_falsy_of_an_option_some_zero_is_truthy() {
    // Some(0) is not the default of Option<i32>, so by the table alone it is truthy.
    assert_eq!(or_if_falsy(&[None, Some(0), Some(1)]), Some(0));
}

#[test]
fn or_if_falsy_of_an_empty_slice_is_the_empty_answer() {
    assert_eq!(or_if_falsy::<i32>(&[]), 0);
    assert_eq!(or_if_falsy::<f64>(&[]), 0.0);
    assert_eq!(or_if_falsy::<String>(&[]), "");
    assert_eq!(or_if_falsy::<Vec<i32>>(&[]), Vec::<i32>::new());
    assert!(!or_if_falsy::<bool>(&[]));
    assert_eq!(or_if_falsy::<Option<i32>>(&[]), None);
}

#[test]
fn or_if_falsy_keeps_nan_as_truthy() {
    assert!(or_if_falsy(&[f64::NAN, 1.0]).is_nan());
    assert!(or_if_falsy(&[0.0, f32::NAN]).is_nan());
}

#[test]
fn or_if_falsy_of_all_falsy_returns_the_last_argument_itself() {
    // nullish.md: "`or_if_falsy` returns its last argument — not null, because two falsy
    // values need not be equal". Two falsy floats are not the same value.
    let last: f64 = or_if_falsy(&[0.0, -0.0]);
    assert_eq!(last.to_bits(), (-0.0_f64).to_bits());
    let last: f64 = or_if_falsy(&[-0.0, 0.0]);
    assert_eq!(last.to_bits(), (0.0_f64).to_bits());
}

#[test]
fn or_if_falsy_of_all_falsy_returns_the_callers_last_value_for_a_custom_type() {
    #[derive(Clone, Debug, Default)]
    struct Tagged(i32, &'static str);
    impl PartialEq for Tagged {
        fn eq(&self, other: &Self) -> bool {
            self.0 == other.0
        }
    }
    let got = or_if_falsy(&[Tagged(0, "first"), Tagged(0, "last")]);
    assert_eq!(got.1, "last");
}

#[test]
fn or_if_falsy_builds_the_default_once_however_long_the_slice() {
    thread_local!(static BUILT: Cell<u32> = const { Cell::new(0) });
    #[derive(Clone, PartialEq)]
    struct Costly(i32);
    impl Default for Costly {
        fn default() -> Self {
            BUILT.set(BUILT.get() + 1);
            Costly(0)
        }
    }
    let values = vec![Costly(0); 50];
    BUILT.set(0);
    let _ = or_if_falsy(&values);
    assert_eq!(BUILT.get(), 1);
}

#[test]
fn or_if_falsy_clones_only_the_value_it_returns() {
    #[derive(Debug, PartialEq, Default)]
    struct Box2(Vec<i32>);
    impl Clone for Box2 {
        fn clone(&self) -> Self {
            CLONES.set(CLONES.get() + 1);
            Box2(self.0.clone())
        }
    }
    thread_local!(static CLONES: Cell<u32> = const { Cell::new(0) });
    let values = [Box2(vec![]), Box2(vec![1]), Box2(vec![2])];
    CLONES.set(0);
    assert_eq!(or_if_falsy(&values), Box2(vec![1]));
    assert_eq!(CLONES.get(), 1);
}
