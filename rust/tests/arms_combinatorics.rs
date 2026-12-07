//! combinations, permutations, next_permutation and prev_permutation against references
//! written from docs/modules/combinatorics.md: the order is enumerated from positions, here
//! by a depth-first search, and arrangements by sorting.

mod support;

use morfo::{combinations, next_permutation, permutations, prev_permutation};
use std::collections::BTreeSet;
use support::counting::{self, Counted};

/// Every increasing list of `r` positions below `n`, in lexicographic order.
fn reference_combination_positions(n: usize, r: usize) -> Vec<Vec<usize>> {
    fn walk(n: usize, r: usize, start: usize, chosen: &mut Vec<usize>, out: &mut Vec<Vec<usize>>) {
        if chosen.len() == r {
            out.push(chosen.clone());
            return;
        }
        for i in start..n {
            chosen.push(i);
            walk(n, r, i + 1, chosen, out);
            chosen.pop();
        }
    }
    let mut out = Vec::new();
    if r <= n {
        walk(n, r, 0, &mut Vec::new(), &mut out);
    }
    out
}

/// Every ordered list of `r` distinct positions below `n`, in lexicographic order.
fn reference_permutation_positions(n: usize, r: usize) -> Vec<Vec<usize>> {
    fn walk(
        n: usize,
        r: usize,
        used: &mut Vec<bool>,
        chosen: &mut Vec<usize>,
        out: &mut Vec<Vec<usize>>,
    ) {
        if chosen.len() == r {
            out.push(chosen.clone());
            return;
        }
        for i in 0..n {
            if !used[i] {
                used[i] = true;
                chosen.push(i);
                walk(n, r, used, chosen, out);
                chosen.pop();
                used[i] = false;
            }
        }
    }
    let mut out = Vec::new();
    if r <= n {
        walk(n, r, &mut vec![false; n], &mut Vec::new(), &mut out);
    }
    out
}

fn choose<T: Clone>(items: &[T], positions: &[usize]) -> Vec<T> {
    positions.iter().map(|&i| items[i].clone()).collect()
}

#[test]
fn combinations_match_the_position_order_for_every_small_shape() {
    for n in 0..=7 {
        let items: Vec<i32> = (0..n as i32).map(|i| 100 - i).collect();
        for r in 0..=n + 2 {
            let expected: Vec<Vec<i32>> = reference_combination_positions(n, r)
                .iter()
                .map(|p| choose(&items, p))
                .collect();
            assert_eq!(
                combinations(&items, r).collect::<Vec<_>>(),
                expected,
                "n {n} r {r}"
            );
        }
    }
}

#[test]
fn permutations_match_the_position_order_for_every_small_shape() {
    for n in 0..=6 {
        let items: Vec<char> = (0..n as u8).map(|i| (b'z' - i) as char).collect();
        for r in 0..=n + 2 {
            let expected: Vec<Vec<char>> = reference_permutation_positions(n, r)
                .iter()
                .map(|p| choose(&items, p))
                .collect();
            assert_eq!(
                permutations(&items, r).collect::<Vec<_>>(),
                expected,
                "n {n} r {r}"
            );
        }
    }
}

#[test]
fn non_copy_elements_are_cloned_into_each_selection() {
    let words: Vec<String> = ["a", "b", "c"].iter().map(|s| s.to_string()).collect();
    let pairs: Vec<Vec<String>> = combinations(&words, 2).collect();
    assert_eq!(pairs[2], vec!["b".to_string(), "c".to_string()]);
    let ordered: Vec<Vec<String>> = permutations(&words, 2).collect();
    assert_eq!(ordered[3], vec!["b".to_string(), "c".to_string()]);
    assert_eq!(words.len(), 3);
}

#[test]
fn r_of_zero_yields_one_empty_selection_and_past_the_end_nothing() {
    assert_eq!(
        combinations(&[1, 2], 0).collect::<Vec<_>>(),
        [Vec::<i32>::new()]
    );
    assert_eq!(
        permutations(&[1, 2], 0).collect::<Vec<_>>(),
        [Vec::<i32>::new()]
    );
    assert_eq!(combinations::<i32>(&[], 0).count(), 1);
    assert_eq!(permutations::<i32>(&[], 0).count(), 1);
    assert_eq!(combinations(&[1, 2], 3).count(), 0);
    assert_eq!(permutations(&[1, 2], 3).count(), 0);
    assert_eq!(combinations::<i32>(&[], 1).count(), 0);
    assert_eq!(permutations::<i32>(&[], 1).count(), 0);
}

#[test]
fn every_selection_is_a_fresh_vec() {
    // A reused scratch buffer would make these equal to the last selection.
    let collected: Vec<Vec<i32>> = combinations(&[1, 2, 3, 4], 2).collect();
    let as_set: BTreeSet<Vec<i32>> = collected.iter().cloned().collect();
    assert_eq!(collected.len(), 6);
    assert_eq!(as_set.len(), 6);
    let collected: Vec<Vec<i32>> = permutations(&[1, 2, 3], 3).collect();
    let as_set: BTreeSet<Vec<i32>> = collected.iter().cloned().collect();
    assert_eq!(as_set.len(), 6);
}

#[test]
fn a_held_selection_survives_further_steps() {
    let mut it = combinations(&[1, 2, 3], 2);
    let mut first = it.next().unwrap();
    let second = it.next().unwrap();
    first[0] = 99;
    assert_eq!(it.next(), Some(vec![2, 3]));
    assert_eq!(first, [99, 2]);
    assert_eq!(second, [1, 3]);
}

#[test]
fn duplicates_are_kept_because_positions_are_what_is_enumerated() {
    assert_eq!(
        combinations(&['a', 'a'], 1).collect::<Vec<_>>(),
        [vec!['a'], vec!['a']]
    );
    assert_eq!(permutations(&[1, 1], 2).count(), 2);
    assert_eq!(permutations(&[1, 1, 1], 2).count(), 6);
}

#[test]
fn the_input_is_not_sorted_and_not_changed() {
    let values = vec![3, 1, 2];
    let first = combinations(&values, 2).next();
    assert_eq!(first, Some(vec![3, 1]));
    let first = permutations(&values, 3).next();
    assert_eq!(first, Some(vec![3, 1, 2]));
    assert_eq!(values, [3, 1, 2]);
}

#[test]
fn stopping_early_visits_only_what_was_taken() {
    counting::reset();
    let items: Vec<Counted> = (0..20).map(Counted).collect();
    let taken: Vec<_> = combinations(&items, 5).take(3).collect();
    assert_eq!(taken.len(), 3);
    assert_eq!(counting::clones(), 15);
    counting::reset();
    let taken: Vec<_> = permutations(&items, 5).take(3).collect();
    assert_eq!(taken.len(), 3);
    assert_eq!(counting::clones(), 15);
}

#[test]
fn creating_the_iterator_visits_nothing() {
    counting::reset();
    let items: Vec<Counted> = (0..5).map(Counted).collect();
    let c = combinations(&items, 2);
    let p = permutations(&items, 2);
    assert_eq!(counting::clones(), 0);
    drop((c, p));
}

#[test]
fn sizes_that_would_explode_stay_lazy() {
    // C(64, 32) is about 1.8 * 10^18 selections, and 1000! has 2568 digits.
    let items: Vec<usize> = (0..64).collect();
    let mut combos = combinations(&items, 32);
    assert_eq!(combos.next().unwrap(), (0..32).collect::<Vec<_>>());
    assert_eq!(
        combos.next().unwrap(),
        (0..31).chain(std::iter::once(32)).collect::<Vec<_>>()
    );
    let big: Vec<usize> = (0..1000).collect();
    let mut perms = permutations(&big, 1000);
    assert_eq!(perms.next().unwrap(), big);
    let second = perms.next().unwrap();
    assert_eq!(&second[..998], &big[..998]);
    assert_eq!(&second[998..], &[999, 998]);
}

#[test]
fn an_exhausted_iterator_stays_exhausted() {
    let mut it = combinations(&[1, 2], 2);
    assert!(it.next().is_some());
    assert!(it.next().is_none());
    assert!(it.next().is_none());
    let mut it = permutations(&[1, 2], 1);
    assert_eq!(it.next(), Some(vec![1]));
    assert_eq!(it.next(), Some(vec![2]));
    assert_eq!(it.next(), None);
    assert_eq!(it.next(), None);
}

#[test]
fn a_second_call_starts_over() {
    let items = [1, 2, 3];
    let once: Vec<Vec<i32>> = combinations(&items, 2).collect();
    let again: Vec<Vec<i32>> = combinations(&items, 2).collect();
    assert_eq!(once, again);
    let once: Vec<Vec<i32>> = permutations(&items, 2).collect();
    let again: Vec<Vec<i32>> = permutations(&items, 2).collect();
    assert_eq!(once, again);
}

// ---------------------------------------------------------------- the in-place pair

fn sorted_arrangements(mut values: Vec<i32>) -> Vec<Vec<i32>> {
    // Every distinct arrangement, from the position references, sorted and deduplicated.
    values.sort_unstable();
    let positions = reference_permutation_positions(values.len(), values.len());
    let as_set: BTreeSet<Vec<i32>> = positions.iter().map(|p| choose(&values, p)).collect();
    as_set.into_iter().collect()
}

#[test]
fn walking_forward_visits_every_distinct_arrangement_in_order() {
    for input in [
        vec![],
        vec![1],
        vec![1, 2, 3],
        vec![1, 1, 2],
        vec![2, 2, 2],
        vec![1, 2, 2, 3, 3],
        vec![1, 2, 3, 4, 5, 6],
    ] {
        let expected = sorted_arrangements(input.clone());
        let mut values = input.clone();
        values.sort_unstable();
        let mut walked = vec![values.clone()];
        while next_permutation(&mut values) {
            walked.push(values.clone());
        }
        assert_eq!(walked, expected, "{input:?}");
        // The wrap at the end leaves it ascending, and false.
        let mut ascending = input.clone();
        ascending.sort_unstable();
        assert_eq!(values, ascending, "{input:?}");
    }
}

#[test]
fn walking_backward_visits_every_distinct_arrangement_in_reverse() {
    for input in [
        vec![],
        vec![1],
        vec![1, 2, 3],
        vec![1, 1, 2],
        vec![2, 2, 2],
        vec![1, 2, 2, 3, 3],
        vec![1, 2, 3, 4, 5, 6],
    ] {
        let mut expected = sorted_arrangements(input.clone());
        expected.reverse();
        let mut values = input.clone();
        values.sort_unstable_by(|a, b| b.cmp(a));
        let mut walked = vec![values.clone()];
        while prev_permutation(&mut values) {
            walked.push(values.clone());
        }
        assert_eq!(walked, expected, "{input:?}");
    }
}

#[test]
fn the_wraps_are_the_other_end() {
    let mut descending = [3, 2, 1];
    assert!(!next_permutation(&mut descending));
    assert_eq!(descending, [1, 2, 3]);
    let mut ascending = [1, 2, 3];
    assert!(!prev_permutation(&mut ascending));
    assert_eq!(ascending, [3, 2, 1]);
}

#[test]
fn empty_and_single_are_left_alone() {
    let mut none: [i32; 0] = [];
    assert!(!next_permutation(&mut none));
    assert!(!prev_permutation(&mut none));
    let mut one = [5];
    assert!(!next_permutation(&mut one));
    assert!(!prev_permutation(&mut one));
    assert_eq!(one, [5]);
}

#[test]
fn prev_undoes_next_on_every_arrangement() {
    let mut values = vec![1, 2, 2, 3];
    loop {
        let before = values.clone();
        let moved = next_permutation(&mut values);
        if moved {
            assert!(prev_permutation(&mut values));
            assert_eq!(values, before);
            next_permutation(&mut values);
        } else {
            break;
        }
    }
}

#[test]
fn the_in_place_pair_needs_only_ord() {
    #[derive(Debug, PartialEq, Eq, PartialOrd, Ord)]
    struct NotClone(i32);
    let mut values = [NotClone(1), NotClone(2)];
    assert!(next_permutation(&mut values));
    assert_eq!(values, [NotClone(2), NotClone(1)]);
    assert!(prev_permutation(&mut values));
    assert_eq!(values, [NotClone(1), NotClone(2)]);
    let mut words = ["b".to_string(), "a".to_string()];
    assert!(prev_permutation(&mut words));
    assert_eq!(words, ["a".to_string(), "b".to_string()]);
}

#[test]
fn next_on_a_sub_slice_touches_only_the_sub_slice() {
    let mut values = [9, 1, 2, 9];
    assert!(next_permutation(&mut values[1..3]));
    assert_eq!(values, [9, 2, 1, 9]);
}
