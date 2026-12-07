//! Values that count what a function does to them. The counters are per thread, and each
//! test runs in its own, so tests in one binary do not disturb each other.

use std::cell::Cell;
use std::cmp::Ordering;
use std::hash::{Hash, Hasher};

thread_local! {
    static COMPARES: Cell<u64> = const { Cell::new(0) };
    static CLONES: Cell<u64> = const { Cell::new(0) };
    static HASHES: Cell<u64> = const { Cell::new(0) };
}

pub fn reset() {
    COMPARES.set(0);
    CLONES.set(0);
    HASHES.set(0);
}

pub fn compares() -> u64 {
    COMPARES.get()
}

pub fn clones() -> u64 {
    CLONES.get()
}

pub fn hashes() -> u64 {
    HASHES.get()
}

/// An `i32` that counts every comparison, clone and hash of it. `==` counts as a comparison
/// too, so nothing a function does to it goes unseen.
#[derive(Debug)]
pub struct Counted(pub i32);

impl Clone for Counted {
    fn clone(&self) -> Self {
        CLONES.set(CLONES.get() + 1);
        Counted(self.0)
    }
}

impl PartialEq for Counted {
    fn eq(&self, other: &Self) -> bool {
        COMPARES.set(COMPARES.get() + 1);
        self.0 == other.0
    }
}

impl Eq for Counted {}

impl Ord for Counted {
    fn cmp(&self, other: &Self) -> Ordering {
        COMPARES.set(COMPARES.get() + 1);
        self.0.cmp(&other.0)
    }
}

impl PartialOrd for Counted {
    fn partial_cmp(&self, other: &Self) -> Option<Ordering> {
        Some(self.cmp(other))
    }
}

impl Hash for Counted {
    fn hash<H: Hasher>(&self, state: &mut H) {
        HASHES.set(HASHES.get() + 1);
        self.0.hash(state);
    }
}

/// `n` counted values, shuffled by a fixed multiplicative congruence so the order is the same
/// on every run and is not sorted.
pub fn scrambled(n: usize) -> Vec<Counted> {
    (0..n)
        .map(|i| {
            let i = i as u64;
            Counted((i.wrapping_mul(2_654_435_761) % 1_000_003) as i32)
        })
        .collect()
}

/// An iterator that reports its `next` calls and `into_iter` traversals to the shared cells
/// handed to it, and gives no size hint.
pub struct Probe<I> {
    pub inner: I,
    pub nexts: std::rc::Rc<Cell<u64>>,
}

impl<I: Iterator> Iterator for Probe<I> {
    type Item = I::Item;

    fn next(&mut self) -> Option<I::Item> {
        self.nexts.set(self.nexts.get() + 1);
        self.inner.next()
    }
}
