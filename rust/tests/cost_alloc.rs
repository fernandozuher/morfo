//! The allocation side of the cost rows, under a counting global allocator. The counters are
//! per thread, so this binary's tests can run in parallel and no other thread disturbs them.

use morfo::{
    at, combinations, counter, distinct, gcd, group_by, largest, lcm, merge, minmax, mod_pow,
    next_permutation, or_if_falsy, or_if_none, permutations, prev_permutation, print_sep,
    reduce_many, smallest, zip_longest,
};
use std::alloc::{GlobalAlloc, Layout, System};
use std::cell::Cell;

struct Counting;

thread_local! {
    static ALLOCATIONS: Cell<u64> = const { Cell::new(0) };
    static LIVE: Cell<i64> = const { Cell::new(0) };
    static PEAK: Cell<i64> = const { Cell::new(0) };
}

fn note_alloc(size: usize) {
    ALLOCATIONS.set(ALLOCATIONS.get() + 1);
    let live = LIVE.get() + size as i64;
    LIVE.set(live);
    if live > PEAK.get() {
        PEAK.set(live);
    }
}

fn note_dealloc(size: usize) {
    LIVE.set(LIVE.get() - size as i64);
}

// SAFETY: forwards every call to the System allocator; only counts on the side.
unsafe impl GlobalAlloc for Counting {
    unsafe fn alloc(&self, layout: Layout) -> *mut u8 {
        note_alloc(layout.size());
        unsafe { System.alloc(layout) }
    }

    unsafe fn dealloc(&self, ptr: *mut u8, layout: Layout) {
        note_dealloc(layout.size());
        unsafe { System.dealloc(ptr, layout) }
    }

    unsafe fn realloc(&self, ptr: *mut u8, layout: Layout, new_size: usize) -> *mut u8 {
        note_dealloc(layout.size());
        note_alloc(new_size);
        unsafe { System.realloc(ptr, layout, new_size) }
    }
}

#[global_allocator]
static COUNTING: Counting = Counting;

/// What a call allocated: the number of allocations, and the most bytes live at once above
/// where it started.
fn measure<R>(call: impl FnOnce() -> R) -> (u64, i64, R) {
    let start_count = ALLOCATIONS.get();
    let start_live = LIVE.get();
    PEAK.set(start_live);
    let result = call();
    (
        ALLOCATIONS.get() - start_count,
        PEAK.get() - start_live,
        result,
    )
}

#[test]
fn the_arithmetic_allocates_nothing() {
    let values = [12_u64, 18, 30];
    let (count, _, _) = measure(|| gcd(values.iter().copied()));
    assert_eq!(count, 0);
    let (count, _, _) = measure(|| lcm(values.iter().copied()));
    assert_eq!(count, 0);
    let (count, _, _) = measure(|| mod_pow(3_u64, u64::MAX, u64::MAX));
    assert_eq!(count, 0);
}

#[test]
fn at_and_the_in_place_pair_allocate_nothing() {
    let values = vec![3, 1, 2];
    let (count, _, _) = measure(|| *at(&values, -1));
    assert_eq!(count, 0);
    let mut values: Vec<i32> = (0..1024).collect();
    let (count, _, _) = measure(|| next_permutation(&mut values));
    assert_eq!(count, 0);
    let (count, _, _) = measure(|| prev_permutation(&mut values));
    assert_eq!(count, 0);
}

#[test]
fn minmax_allocates_nothing() {
    let (count, _, _) = measure(|| minmax([1, 2, 3].into_iter().chain(std::iter::once(5))));
    assert_eq!(count, 0);
}

#[test]
fn reduce_many_allocates_nothing_of_its_own() {
    let (count, _, _) = measure(|| {
        reduce_many!(
            0..1000,
            |a, v: &i32| a + v,
            0,
            |a, v: &i32| a ^ v,
            0,
            |a: i32, v: &i32| a.max(*v),
            0
        )
    });
    assert_eq!(count, 0);
}

#[test]
fn merge_allocates_once_when_it_knows_the_size() {
    let a: Vec<i32> = (0..1024).map(|x| x * 2).collect();
    let b: Vec<i32> = (0..1024).map(|x| x * 2 + 1).collect();
    let (count, peak, merged) = measure(|| merge(a.iter().copied(), b.iter().copied()));
    assert_eq!(count, 1);
    assert_eq!(peak, (2048 * size_of::<i32>()) as i64);
    assert_eq!(merged.len(), 2048);
}

#[test]
fn zip_longest_allocates_once_when_it_knows_the_size() {
    let a: Vec<i32> = (0..1024).collect();
    let b: Vec<i32> = (0..512).collect();
    let (count, peak, pairs) = measure(|| zip_longest(a.iter().copied(), b.iter().copied(), 0));
    assert_eq!(count, 1);
    assert_eq!(peak, (1024 * size_of::<(i32, i32)>()) as i64);
    assert_eq!(pairs.len(), 1024);
}

#[test]
fn smallest_and_largest_allocate_only_the_copy() {
    let values: Vec<i32> = (0..4096).rev().collect();
    let (count, peak, _) = measure(|| smallest(&values, 8));
    assert_eq!(count, 1);
    assert_eq!(peak, (4096 * size_of::<i32>()) as i64);
    let (count, _, _) = measure(|| largest(&values, 8));
    assert_eq!(count, 1);
}

#[test]
fn distinct_with_a_known_size_holds_one_set_and_one_vector() {
    let values: Vec<i32> = (0..1024).collect();
    let (count, _, kept) = measure(|| distinct(values.iter().copied()));
    assert_eq!(count, 2);
    assert_eq!(kept.len(), 1024);
    let few: Vec<i32> = (0..4096).map(|x| x % 3).collect();
    let (count, _, kept) = measure(|| distinct(few.iter().copied()));
    assert_eq!(count, 2);
    assert_eq!(kept.len(), 3);
}

#[test]
fn counter_and_group_by_of_few_keys_allocate_a_handful() {
    let (count, _, counts) = measure(|| counter((0..4096).map(|x| x % 3)));
    assert_eq!(counts.len(), 3);
    assert!(count <= 2, "{count} allocations");
    let (count, _, groups) = measure(|| group_by(0..4096, |x| x % 3));
    assert_eq!(groups.len(), 3);
    // The map, and each group's vector growing by doubling: about log n allocations each.
    assert!(count <= 60, "{count} allocations");
}

#[test]
fn combinations_hold_the_positions_and_allocate_one_vec_per_item() {
    let items: Vec<u32> = (0..20).collect();
    let (count, peak, produced) = measure(|| combinations(&items, 3).count());
    assert_eq!(produced, 1140);
    assert_eq!(count, 1 + 1140);
    // The positions and one selection at a time: O(r), far below the items' total.
    assert_eq!(peak, (3 * size_of::<usize>() + 3 * size_of::<u32>()) as i64);
}

#[test]
fn permutations_hold_index_and_cycle_bookkeeping_and_one_vec_per_item() {
    let items: Vec<u32> = (0..20).collect();
    let (count, peak, produced) = measure(|| permutations(&items, 2).count());
    assert_eq!(produced, 380);
    assert_eq!(count, 2 + 380);
    // 20 positions and 2 cycle counters, then a selection: O(n), and no more.
    let bookkeeping = 20 * size_of::<usize>() + 2 * size_of::<usize>();
    assert_eq!(peak, (bookkeeping + 2 * size_of::<u32>()) as i64);
}

#[test]
fn creating_an_iterator_past_the_end_allocates_nothing_for_r() {
    let items = [1_u32, 2, 3];
    let (_, peak, produced) = measure(|| combinations(&items, 1 << 40).count());
    assert_eq!(produced, 0);
    assert!(peak < 1024, "peak of {peak} bytes for an empty result");
}

#[test]
fn the_nullish_pair_allocates_only_the_clone_it_returns() {
    let values = [vec![], vec![1, 2]];
    let (count, _, got) = measure(|| or_if_falsy(&values));
    assert_eq!(got, [1, 2]);
    assert_eq!(count, 1);
    let (count, _, got) = measure(|| or_if_falsy::<i32>(&[0, 1]));
    assert_eq!(got, 1);
    assert_eq!(count, 0);
    let options = [None, Some("x".to_string())];
    let (count, _, got) = measure(|| or_if_none(&options));
    assert_eq!(got.as_deref(), Some("x"));
    assert_eq!(count, 1);
}

// The line is built in one String: a String an element, a Vec of them and the joined line
// were a thousand allocations and more here. What is left is the line and what stdout takes.
#[test]
fn print_builds_its_line_in_one_string() {
    let values: Vec<i64> = (0..1000).collect();
    let (allocations, _, ()) = measure(|| print_sep(&values, ", "));
    assert!(allocations <= 16, "{allocations} allocations");
}
