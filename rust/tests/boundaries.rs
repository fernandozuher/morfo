//! Step 5 outside the reader: sizes near the limits of the address space, iterators whose
//! size hints are wrong, and no recursion anywhere that the stack would pay for.

mod support;

use morfo::{
    at, combinations, counter, distinct, gcd, group_by, largest, lcm, merge, minmax,
    next_permutation, permutations, prev_permutation, smallest, zip_longest,
};
use std::thread;

/// An iterator whose size hint says what the caller wants it to say.
struct Hinted<I> {
    inner: I,
    hint: (usize, Option<usize>),
}

impl<I: Iterator> Iterator for Hinted<I> {
    type Item = I::Item;

    fn next(&mut self) -> Option<I::Item> {
        self.inner.next()
    }

    fn size_hint(&self) -> (usize, Option<usize>) {
        self.hint
    }
}

fn hinted(values: Vec<i32>, hint: (usize, Option<usize>)) -> Hinted<std::vec::IntoIter<i32>> {
    Hinted {
        inner: values.into_iter(),
        hint,
    }
}

#[test]
fn a_size_hint_that_is_too_low_loses_nothing() {
    let low = (0, Some(0));
    assert_eq!(
        merge(hinted(vec![1, 3], low), hinted(vec![2], low)),
        [1, 2, 3]
    );
    assert_eq!(distinct(hinted(vec![1, 1, 2], low)), [1, 2]);
    assert_eq!(
        zip_longest(hinted(vec![1, 2], low), hinted(vec![3], low), 0),
        [(1, 3), (2, 0)]
    );
    assert_eq!(minmax(hinted(vec![2, 1], low)), Some((1, 2)));
    assert_eq!(gcd(hinted(vec![6, 9], low)), 3);
    assert_eq!(counter(hinted(vec![1, 1], low))[&1], 2);
    assert_eq!(group_by(hinted(vec![1, 2], low), |x| *x)[&2], [2]);
}

#[test]
fn a_size_hint_that_is_too_high_adds_nothing() {
    let high = (1000, None);
    assert_eq!(merge(hinted(vec![1], high), hinted(vec![2], high)), [1, 2]);
    assert_eq!(distinct(hinted(vec![1], high)), [1]);
    assert_eq!(
        zip_longest(hinted(vec![1], high), hinted(vec![2], high), 0),
        [(1, 2)]
    );
}

#[test]
fn an_enormous_r_on_permutations_yields_nothing() {
    assert_eq!(permutations(&[1, 2, 3], usize::MAX).count(), 0);
    assert_eq!(permutations::<i32>(&[], usize::MAX).count(), 0);
}

#[test]
fn smallest_and_largest_of_an_enormous_k_are_the_whole_sorted_input() {
    assert_eq!(smallest(&[2, 1], usize::MAX), [1, 2]);
    assert_eq!(largest(&[1, 2], usize::MAX), [2, 1]);
}

#[test]
fn slices_of_zero_sized_values_are_as_long_as_their_length_says() {
    let many = vec![(); 1000];
    assert_eq!(combinations(&many, 3).take(2).count(), 2);
    assert_eq!(permutations(&many, 3).take(2).count(), 2);
    assert_eq!(smallest(&many, 3).len(), 3);
    let mut values = vec![(); 5];
    assert!(!next_permutation(&mut values));
    assert!(!prev_permutation(&mut values));
    assert_eq!(at(&many, -1), &());
}

#[test]
fn nothing_recurses_on_large_inputs() {
    // A stack of 32 KB holds no recursion proportional to any of these sizes.
    let worker = thread::Builder::new()
        .stack_size(32 * 1024)
        .spawn(|| {
            let big: Vec<u32> = (0..200_000).collect();
            assert_eq!(
                combinations(&big, 100_000).next().map(|v| v.len()),
                Some(100_000)
            );
            assert_eq!(
                permutations(&big, 100_000).next().map(|v| v.len()),
                Some(100_000)
            );
            let mut values = big.clone();
            assert!(next_permutation(&mut values));
            assert!(prev_permutation(&mut values));
            assert_eq!(gcd(big.iter().map(|v| v * 3 + 3)), 3);
            assert_eq!(lcm(big.iter().map(|_| 2u32)), 2);
            assert_eq!(minmax(big.clone()), Some((0, 199_999)));
            assert_eq!(merge(big.clone(), Vec::new()).len(), 200_000);
            assert_eq!(distinct(big.clone()).len(), 200_000);
            assert_eq!(smallest(&big, 3), [0, 1, 2]);
        })
        .expect("a thread");
    worker.join().expect("no stack overflow");
}
