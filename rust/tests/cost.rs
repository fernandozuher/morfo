//! The cost rows of docs/modules that apply to Rust, counted: comparisons, clones, hashes,
//! key calls and steps, at sizes n and 2n. Nothing here reads a clock. Allocations are in
//! cost_alloc.rs, and output through a process in io_process.rs.

mod support;

use morfo::{
    combinations, counter, distinct, get_or, group_by, largest, merge, minmax, next_permutation,
    permutations, prev_permutation, reduce_many, smallest, zip_longest,
};
use std::cell::Cell;
use std::collections::HashMap;
use std::rc::Rc;
use support::counting::{self, Counted, Probe, scrambled};

const SIZES: [usize; 2] = [1024, 2048];

fn counted_range(range: impl Iterator<Item = i32>) -> Vec<Counted> {
    range.map(Counted).collect()
}

fn factorial(n: u64) -> u64 {
    (1..=n).product()
}

fn binomial(n: u64, r: u64) -> u64 {
    (0..r).fold(1, |acc, i| acc * (n - i) / (i + 1))
}

// ---------------------------------------------------------------- merge

#[test]
fn merge_takes_one_comparison_per_element_placed_while_both_sides_last() {
    for n in SIZES {
        let n32 = n as i32;
        // Interleaved: every element but the last needs a comparison.
        counting::reset();
        let a = counted_range((0..n32).map(|i| 2 * i));
        let b = counted_range((0..n32).map(|i| 2 * i + 1));
        let _ = merge(a, b);
        assert_eq!(counting::compares(), 2 * n as u64 - 1);
        assert_eq!(counting::clones(), 0);
        // All of a below all of b: only the elements of a are compared.
        counting::reset();
        let _ = merge(counted_range(0..n32), counted_range(n32..2 * n32));
        assert_eq!(counting::compares(), n as u64);
        // All of b below all of a: only the elements of b are compared.
        counting::reset();
        let _ = merge(counted_range(n32..2 * n32), counted_range(0..n32));
        assert_eq!(counting::compares(), n as u64);
    }
}

// ---------------------------------------------------------------- smallest and largest

fn inputs(n: usize) -> Vec<Vec<Counted>> {
    let n32 = n as i32;
    vec![
        scrambled(n),
        counted_range(0..n32),
        counted_range((0..n32).rev()),
        (0..n32).map(|_| Counted(7)).collect(),
        // Organ pipe, up then down.
        counted_range((0..n32 / 2).chain((0..n32 / 2).rev())),
    ]
}

fn comparisons(run: impl FnOnce()) -> u64 {
    counting::reset();
    run();
    counting::compares()
}

#[test]
fn smallest_and_largest_stay_near_linear_for_a_small_k() {
    // O(n + k log k): a full sort of 65536 would be about 16n comparisons.
    let n = 1 << 16;
    let k = 16;
    let bound = 8 * n as u64 + 4 * (k as u64) * 4;
    for values in inputs(n) {
        let c = comparisons(|| {
            let _ = smallest(&values, k);
        });
        assert!(c <= bound, "smallest took {c} comparisons, bound {bound}");
        let c = comparisons(|| {
            let _ = largest(&values, k);
        });
        assert!(c <= bound, "largest took {c} comparisons, bound {bound}");
    }
}

#[test]
fn smallest_and_largest_grow_near_linearly_when_n_doubles() {
    let k = 8;
    for (small, large) in inputs(SIZES[0]).into_iter().zip(inputs(SIZES[1])) {
        let at_n = comparisons(|| {
            let _ = smallest(&small, k);
        });
        let at_2n = comparisons(|| {
            let _ = smallest(&large, k);
        });
        assert!(
            at_2n * 10 <= at_n * 25,
            "smallest: {at_n} comparisons at n, {at_2n} at 2n"
        );
        let at_n = comparisons(|| {
            let _ = largest(&small, k);
        });
        let at_2n = comparisons(|| {
            let _ = largest(&large, k);
        });
        assert!(
            at_2n * 10 <= at_n * 25,
            "largest: {at_n} comparisons at n, {at_2n} at 2n"
        );
    }
}

#[test]
fn smallest_and_largest_copy_each_element_once() {
    for n in SIZES {
        let values = scrambled(n);
        for k in [0, 1, n / 2, n, n + 1] {
            counting::reset();
            let _ = smallest(&values, k);
            assert_eq!(counting::clones(), n as u64, "smallest n {n} k {k}");
            counting::reset();
            let _ = largest(&values, k);
            assert_eq!(counting::clones(), n as u64, "largest n {n} k {k}");
        }
    }
}

// ---------------------------------------------------------------- reduce_many

#[test]
fn reduce_many_makes_n_times_k_operation_calls_in_one_traversal() {
    for n in SIZES {
        let calls = Cell::new(0_u64);
        let nexts = Rc::new(Cell::new(0));
        let source = Probe {
            inner: 0..n as i32,
            nexts: nexts.clone(),
        };
        let bump = |acc: i32, _: &i32| {
            calls.set(calls.get() + 1);
            acc
        };
        let _ = reduce_many!(source, bump, 0, bump, 0);
        assert_eq!(calls.get(), 2 * n as u64);
        assert_eq!(nexts.get(), n as u64 + 1);

        calls.set(0);
        nexts.set(0);
        let source = Probe {
            inner: 0..n as i32,
            nexts: nexts.clone(),
        };
        let _ = reduce_many!(
            source, bump, 0, bump, 0, bump, 0, bump, 0, bump, 0, bump, 0, bump, 0, bump, 0
        );
        assert_eq!(calls.get(), 8 * n as u64);
        assert_eq!(nexts.get(), n as u64 + 1);
    }
}

// ---------------------------------------------------------------- get_or

#[test]
fn get_or_hashes_the_key_once_on_a_hit_and_on_a_miss() {
    let mut map = HashMap::new();
    for i in 0..64 {
        map.insert(Counted(i), i);
    }
    counting::reset();
    assert_eq!(get_or(&map, &Counted(5), -1), 5);
    assert_eq!(counting::hashes(), 1);
    counting::reset();
    assert_eq!(get_or(&map, &Counted(1000), -1), -1);
    assert_eq!(counting::hashes(), 1);
}

// ---------------------------------------------------------------- distinct

#[test]
fn distinct_clones_each_value_once_and_hashes_at_most_twice_per_element() {
    for n in SIZES {
        // Every value new: one hash to look, one to store.
        counting::reset();
        let _ = distinct(scrambled(n));
        assert!(counting::hashes() <= 2 * n as u64);
        let unique = counted_range(0..n as i32);
        counting::reset();
        let kept = distinct(unique);
        assert_eq!(kept.len(), n);
        assert_eq!(counting::clones(), n as u64);
        assert!((n as u64..=2 * n as u64).contains(&counting::hashes()));
        // Nothing new after the first: one hash each, and one clone in all.
        let repeated: Vec<Counted> = (0..n).map(|_| Counted(1)).collect();
        counting::reset();
        let kept = distinct(repeated);
        assert_eq!(kept.len(), 1);
        assert_eq!(counting::clones(), 1);
        assert!((n as u64..=n as u64 + 1).contains(&counting::hashes()));
    }
}

#[test]
fn distinct_grows_near_linearly_without_a_size_hint() {
    let hashes_for = |n: usize| {
        let values: Vec<i32> = (0..n as i32).collect();
        counting::reset();
        let source = Probe {
            inner: values.into_iter().map(Counted),
            nexts: Rc::new(Cell::new(0)),
        };
        let _ = distinct(source);
        counting::hashes()
    };
    let (at_n, at_2n) = (hashes_for(SIZES[0]), hashes_for(SIZES[1]));
    assert!(at_2n * 10 <= at_n * 25, "{at_n} hashes at n, {at_2n} at 2n");
    // A rehash on growth is hashing too, but it stays a constant factor.
    assert!(
        at_n <= 5 * SIZES[0] as u64,
        "{at_n} hashes for n = {}",
        SIZES[0]
    );
}

// ---------------------------------------------------------------- group_by and counter

#[test]
fn group_by_calls_the_key_once_and_hashes_once_per_element_for_few_keys() {
    for n in SIZES {
        let calls = Cell::new(0_usize);
        counting::reset();
        let groups = group_by(0..n as i32, |x| {
            calls.set(calls.get() + 1);
            Counted(*x % 3)
        });
        assert_eq!(calls.get(), n);
        assert_eq!(groups.len(), 3);
        // Three keys never fill the map's first allocation: exactly one hash per element.
        assert_eq!(counting::hashes(), n as u64);
    }
}

#[test]
fn group_by_with_every_key_new_grows_near_linearly() {
    let hashes_for = |n: usize| {
        counting::reset();
        let _ = group_by(0..n as i32, |x| Counted(*x));
        counting::hashes()
    };
    let (at_n, at_2n) = (hashes_for(SIZES[0]), hashes_for(SIZES[1]));
    assert!(at_2n * 10 <= at_n * 25, "{at_n} hashes at n, {at_2n} at 2n");
    assert!(at_n <= 5 * SIZES[0] as u64);
}

#[test]
fn counter_makes_no_clones() {
    for n in SIZES {
        counting::reset();
        let counts = counter((0..n as i32).map(|x| Counted(x % 3)));
        assert_eq!(counts.len(), 3);
        assert_eq!(counting::clones(), 0);
        assert_eq!(counting::hashes(), n as u64);
    }
}

// ---------------------------------------------------------------- zip_longest

#[test]
fn zip_longest_clones_the_fill_once_per_missing_element_and_clones_nothing_else() {
    for n in SIZES {
        for (a, b) in [(n, n), (n, n / 2), (n / 2, n), (n, 0), (0, n)] {
            counting::reset();
            let pairs = zip_longest(
                counted_range(0..a as i32),
                counted_range(0..b as i32),
                Counted(0),
            );
            assert_eq!(pairs.len(), a.max(b));
            assert_eq!(counting::clones(), a.abs_diff(b) as u64, "a {a} b {b}");
        }
    }
}

#[test]
fn zip_longest_stops_asking_the_shorter_side_once_it_ends() {
    // The fuse: each side is asked its length plus the one None that ended it.
    for n in SIZES {
        let short_nexts = Rc::new(Cell::new(0));
        let long_nexts = Rc::new(Cell::new(0));
        let short = Probe {
            inner: 0..(n / 2) as i32,
            nexts: short_nexts.clone(),
        };
        let long = Probe {
            inner: 0..n as i32,
            nexts: long_nexts.clone(),
        };
        let _ = zip_longest(short, long, 0);
        assert_eq!(short_nexts.get(), n as u64 / 2 + 1);
        assert_eq!(long_nexts.get(), n as u64 + 1);
    }
}

// ---------------------------------------------------------------- minmax

#[test]
fn minmax_is_linear_with_exact_counts_at_the_extremes() {
    for n in SIZES {
        // Ascending: each element is compared to both ends.
        counting::reset();
        let _ = minmax(counted_range(0..n as i32));
        assert_eq!(counting::compares(), 2 * (n as u64 - 1));
        assert_eq!(counting::clones(), 1);
        // Descending: each element is a new minimum, found by the first comparison.
        counting::reset();
        let _ = minmax(counted_range((0..n as i32).rev()));
        assert_eq!(counting::compares(), n as u64 - 1);
        assert_eq!(counting::clones(), 1);
        // Scrambled: never worse than twice per element.
        counting::reset();
        let _ = minmax(scrambled(n));
        assert!(counting::compares() <= 2 * (n as u64 - 1));
        assert_eq!(counting::clones(), 1);
    }
}

#[test]
fn minmax_clones_only_the_first_element() {
    counting::reset();
    let _ = minmax(vec![Counted(1)]);
    assert_eq!(counting::clones(), 1);
    counting::reset();
    let _ = minmax(Vec::<Counted>::new());
    assert_eq!(counting::clones(), 0);
}

// ---------------------------------------------------------------- combinations and permutations

#[test]
fn combinations_clone_r_elements_per_item() {
    for (n, r) in [(12_u64, 4_u64), (16, 8), (10, 10), (8, 1)] {
        counting::reset();
        let items = counted_range(0..n as i32);
        let produced = combinations(&items, r as usize).count() as u64;
        assert_eq!(produced, binomial(n, r));
        assert_eq!(counting::clones(), binomial(n, r) * r);
    }
}

#[test]
fn permutations_clone_r_elements_per_item() {
    for (n, r) in [(7_u64, 3_u64), (6, 6), (9, 1), (8, 2)] {
        counting::reset();
        let items = counted_range(0..n as i32);
        let produced = permutations(&items, r as usize).count() as u64;
        assert_eq!(produced, factorial(n) / factorial(n - r));
        assert_eq!(counting::clones(), produced * r);
    }
}

#[test]
fn the_first_item_costs_r_clones_however_long_the_input() {
    for n in SIZES {
        counting::reset();
        let items = counted_range(0..n as i32);
        let first = combinations(&items, 3).next();
        assert_eq!(first.map(|v| v.len()), Some(3));
        assert_eq!(counting::clones(), 3);
        counting::reset();
        let first = permutations(&items, 3).next();
        assert_eq!(first.map(|v| v.len()), Some(3));
        assert_eq!(counting::clones(), 3);
    }
}

// ---------------------------------------------------------------- the in-place pair

#[test]
fn walking_every_arrangement_costs_a_constant_number_of_comparisons_per_call() {
    for n in [6, 7, 8] {
        let mut forward = counted_range(0..n);
        let mut calls = 1_u64;
        counting::reset();
        while next_permutation(&mut forward) {
            calls += 1;
        }
        assert_eq!(calls, factorial(n as u64));
        assert!(
            counting::compares() <= 6 * calls,
            "n {n}: {} comparisons for {calls} calls",
            counting::compares()
        );
        assert_eq!(counting::clones(), 0);

        let mut backward = counted_range((0..n).rev());
        let mut calls = 1_u64;
        counting::reset();
        while prev_permutation(&mut backward) {
            calls += 1;
        }
        assert_eq!(calls, factorial(n as u64));
        assert!(counting::compares() <= 6 * calls);
        assert_eq!(counting::clones(), 0);
    }
}

#[test]
fn the_worst_single_call_is_linear() {
    for n in SIZES {
        let mut descending = counted_range((0..n as i32).rev());
        let c = comparisons(|| {
            assert!(!next_permutation(&mut descending));
        });
        assert!(c <= 2 * n as u64, "{c} comparisons for n = {n}");
        let mut ascending = counted_range(0..n as i32);
        let c = comparisons(|| {
            assert!(!prev_permutation(&mut ascending));
        });
        assert!(c <= 2 * n as u64, "{c} comparisons for n = {n}");
    }
}
