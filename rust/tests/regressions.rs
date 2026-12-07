//! Bugs found while testing, each with the test that failed before its fix.

use morfo::{at, combinations, zip_longest};

/// An iterator that does not stay ended: after a `None`, it can yield again, as the Iterator
/// contract allows.
struct Flickering {
    items: Vec<Option<i32>>,
    position: usize,
}

impl Iterator for Flickering {
    type Item = i32;

    fn next(&mut self) -> Option<i32> {
        let item = self.items.get(self.position).copied().flatten();
        self.position += 1;
        item
    }
}

#[test]
fn zip_longest_treats_the_first_end_of_a_side_as_its_end() {
    // Before the fix: `a` was asked again after it ended, and a value it gave then was paired
    // with b, as if the side had not ended at all.
    let a = Flickering {
        items: vec![Some(1), None, Some(2)],
        position: 0,
    };
    let pairs = zip_longest(a, vec![10, 20, 30], 0);
    assert_eq!(pairs, [(1, 10), (0, 20), (0, 30)]);
}

#[test]
fn combinations_with_an_enormous_r_yields_nothing() {
    // Before the fix: the `r` positions were built before `r > n` was looked at, so an
    // `r` read from hostile input panicked (capacity overflow) or asked for terabytes.
    assert_eq!(combinations(&[1, 2, 3], usize::MAX).count(), 0);
    assert_eq!(combinations::<i32>(&[], usize::MAX).count(), 0);
}

#[test]
fn at_on_a_slice_longer_than_isize_max_finds_its_elements() {
    // Before the fix: the length did not fit an isize, so it read as negative and every
    // valid index panicked; the message said "for length -1".
    let huge = vec![(); usize::MAX];
    assert_eq!(at(&huge, 0), &());
    assert_eq!(at(&huge, -1), &());
    assert_eq!(at(&huge, isize::MAX), &());
}
