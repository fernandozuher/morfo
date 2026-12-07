//! Every public item of the crate, reached by the one path the crate documents: the crate
//! root. The tests beside this one exercise each of them; this file fails to compile if one
//! is renamed or dropped.

use std::iter::FusedIterator;

use morfo::{Combinations, Integer, ModPow, Permutations, ReadTuple};

#[test]
fn every_public_item_is_reachable() {
    let _: fn() -> i32 = morfo::read::<i32>;
    let _: fn(usize) -> Vec<i32> = morfo::read_n::<Vec<i32>, i32>;
    let _: fn() -> (i32, i64) = morfo::read_many::<(i32, i64)>;
    let _: fn() -> (i32, i64) = <(i32, i64) as ReadTuple>::read_all;
    let _: fn() -> Vec<i32> = morfo::read_ln::<Vec<i32>, i32>;
    let _ = morfo::read_iter::<i32>;
    let _ = morfo::read_ln_iter::<i32>;
    let _: fn() = morfo::skip_input;
    let _: fn(usize) = morfo::skip_input_n;
    let _: fn() = morfo::skip_input_ln;
    let _: fn(&[i32]) = morfo::print::<i32>;
    let _: fn(&[i32], &str) = morfo::print_sep::<i32>;
    let _: fn(Vec<i32>) = morfo::println::<Vec<i32>>;
    let _ = morfo::at::<i32>;
    let _: fn(&[i32], usize) -> Combinations<'_, i32> = morfo::combinations::<i32>;
    let _: fn(&[i32], usize) -> Permutations<'_, i32> = morfo::permutations::<i32>;
    let _ = morfo::next_permutation::<i32>;
    let _ = morfo::prev_permutation::<i32>;
    let _ = morfo::counter::<i32, Vec<i32>>;
    let _ = morfo::distinct::<i32, Vec<i32>>;
    let _ = morfo::gcd::<i32, Vec<i32>>;
    let _ = morfo::lcm::<i32, Vec<i32>>;
    let _ = morfo::mod_pow::<i32>;
    let _ = morfo::merge::<i32, Vec<i32>, Vec<i32>>;
    let _ = morfo::minmax::<i32, Vec<i32>>;
    let _ = morfo::smallest::<i32>;
    let _ = morfo::largest::<i32>;
    let _ = morfo::zip_longest::<i32, Vec<i32>, Vec<i32>>;
    let _ = morfo::or_if_none::<i32>;
    let _ = morfo::or_if_falsy::<i32>;
    let (a, b) = morfo::reduce_many!([1], |a, v: &i32| a + v, 0, |a, v: &i32| a * v, 1);
    assert_eq!((a, b), (1, 1));
}

/// The two traits name which integers a function takes; a bound is all a caller writes
/// with one.
#[test]
fn the_traits_are_bounds() {
    fn takes<T: Integer + ModPow>(v: T) -> T {
        morfo::mod_pow(morfo::gcd([v, v]), v, v)
    }
    assert_eq!(takes(7u32), 0);
}

/// A selection iterator can be named, kept in a struct, and is fused.
#[test]
fn the_selection_iterators_can_be_named() {
    struct Held<'a> {
        pairs: Combinations<'a, i32>,
        orders: Permutations<'a, i32>,
    }
    fn fused<I: FusedIterator>(_: &I) {}

    let values = [1, 2, 3];
    let mut held = Held {
        pairs: morfo::combinations(&values, 2),
        orders: morfo::permutations(&values, 2),
    };
    fused(&held.pairs);
    fused(&held.orders);
    assert_eq!(held.pairs.by_ref().count(), 3);
    assert_eq!(held.orders.by_ref().count(), 6);
    assert_eq!(held.pairs.next(), None);
    assert_eq!(held.orders.next(), None);
}
