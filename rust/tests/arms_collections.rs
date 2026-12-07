//! What the shared table cannot reach in the collections functions: non-Copy values, Borrow
//! keys, generic IntoIterator inputs, every arity of reduce_many!, and the panic of at.
//! Expected values come from docs/modules/collections.md or from small references below.

mod support;

use morfo::{
    at, counter, distinct, get_or, group_by, largest, merge, minmax, reduce_many, smallest,
    zip_longest,
};
use std::cell::{Cell, RefCell};
use std::collections::{BTreeMap, BTreeSet, HashMap, HashSet, VecDeque};
use std::hash::{BuildHasherDefault, DefaultHasher, Hash, Hasher};
use std::panic::{AssertUnwindSafe, catch_unwind};
use support::counting::{self, Counted};

fn strings(items: &[&str]) -> Vec<String> {
    items.iter().map(|s| s.to_string()).collect()
}

fn panic_text(f: impl FnOnce()) -> String {
    let payload = catch_unwind(AssertUnwindSafe(f)).expect_err("this call panics");
    match payload.downcast_ref::<String>() {
        Some(s) => s.clone(),
        None => payload
            .downcast_ref::<&str>()
            .map(|s| s.to_string())
            .unwrap_or_default(),
    }
}

/// Equal and hashing by its first field only, so that which copy survives can be told apart.
#[derive(Clone, Debug)]
struct Tagged(i32, &'static str);

impl PartialEq for Tagged {
    fn eq(&self, other: &Self) -> bool {
        self.0 == other.0
    }
}

impl Eq for Tagged {}

impl Hash for Tagged {
    fn hash<H: Hasher>(&self, state: &mut H) {
        self.0.hash(state);
    }
}

impl Ord for Tagged {
    fn cmp(&self, other: &Self) -> std::cmp::Ordering {
        self.0.cmp(&other.0)
    }
}

impl PartialOrd for Tagged {
    fn partial_cmp(&self, other: &Self) -> Option<std::cmp::Ordering> {
        Some(self.cmp(other))
    }
}

// A key that is neither Clone nor Copy.
#[derive(Debug, PartialEq, Eq, Hash)]
struct Key(u8);

// ---------------------------------------------------------------- reduce_many!

#[test]
fn reduce_many_of_each_arity() {
    let (a, b) = reduce_many!(1..=4, |a, v: &i32| a + v, 0, |a, v: &i32| a * v, 1);
    assert_eq!((a, b), (10, 24));
    let (a, b, c) = reduce_many!(
        1..=3,
        |a, v: &i32| a + v,
        0,
        |a, v: &i32| a * v,
        1,
        |a: String, v: &i32| a + &v.to_string(),
        String::new()
    );
    assert_eq!((a, b, c.as_str()), (6, 6, "123"));
    let (a, b, c, d) = reduce_many!(
        1..=3,
        |a, _: &i32| a + 1,
        0,
        |a, v: &i32| a + v,
        0,
        |a: i32, v: &i32| a.max(*v),
        i32::MIN,
        |a: i32, v: &i32| a.min(*v),
        i32::MAX
    );
    assert_eq!((a, b, c, d), (3, 6, 3, 1));
    let (a, b, c, d, e) = reduce_many!(
        1..=3,
        |a, v: &i32| a + v,
        0,
        |a, v: &i32| a + v,
        1,
        |a, v: &i32| a + v,
        2,
        |a, v: &i32| a + v,
        3,
        |a, v: &i32| a + v,
        4
    );
    assert_eq!((a, b, c, d, e), (6, 7, 8, 9, 10));
    let (a, b, c, d, e, f) = reduce_many!(
        1..=2,
        |a, v: &i32| a + v,
        0,
        |a, v: &i32| a + v,
        1,
        |a, v: &i32| a + v,
        2,
        |a, v: &i32| a + v,
        3,
        |a, v: &i32| a + v,
        4,
        |a, v: &i32| a + v,
        5
    );
    assert_eq!((a, b, c, d, e, f), (3, 4, 5, 6, 7, 8));
    let (a, b, c, d, e, f, g) = reduce_many!(
        1..=2,
        |a, v: &i32| a + v,
        0,
        |a, v: &i32| a + v,
        1,
        |a, v: &i32| a + v,
        2,
        |a, v: &i32| a + v,
        3,
        |a, v: &i32| a + v,
        4,
        |a, v: &i32| a + v,
        5,
        |a, v: &i32| a + v,
        6
    );
    assert_eq!((a, b, c, d, e, f, g), (3, 4, 5, 6, 7, 8, 9));
    let (a, b, c, d, e, f, g, h) = reduce_many!(
        1..=2,
        |a, v: &i32| a + v,
        0,
        |a, v: &i32| a + v,
        1,
        |a, v: &i32| a + v,
        2,
        |a, v: &i32| a + v,
        3,
        |a, v: &i32| a + v,
        4,
        |a, v: &i32| a + v,
        5,
        |a, v: &i32| a + v,
        6,
        |a, v: &i32| a + v,
        7
    );
    assert_eq!((a, b, c, d, e, f, g, h), (3, 4, 5, 6, 7, 8, 9, 10));
}

#[test]
fn reduce_many_empty_input_yields_the_seeds() {
    let (a, b, c) = reduce_many!(
        Vec::<i32>::new(),
        |a, v: &i32| a + v,
        7,
        |a: String, _: &i32| a,
        "seed".to_string(),
        |a: Vec<i32>, _: &i32| a,
        vec![1]
    );
    assert_eq!((a, b.as_str(), c), (7, "seed", vec![1]));
}

#[test]
fn reduce_many_accepts_a_trailing_comma() {
    let (a, b) = reduce_many!([1, 2], |a, v: &i32| a + v, 0, |a, v: &i32| a * v, 1,);
    assert_eq!((a, b), (3, 2));
}

#[test]
fn reduce_many_folds_non_copy_elements_by_reference() {
    let words = strings(&["bb", "a", "ccc"]);
    let (total, longest) = reduce_many!(
        words,
        |a, v: &String| a + v.len(),
        0,
        |a: String, v: &String| if v.len() > a.len() { v.clone() } else { a },
        String::new()
    );
    assert_eq!((total, longest.as_str()), (6, "ccc"));
}

#[test]
fn reduce_many_takes_any_iterable() {
    let (a, b) = reduce_many!(
        Vec::from([1, 2]),
        |a, v: &i32| a + v,
        0,
        |a, v: &i32| a + v,
        1
    );
    assert_eq!((a, b), (3, 4));
    let (a, b) = reduce_many!(
        [1, 2].iter(),
        |a, v: &&i32| a + **v,
        0,
        |a, v: &&i32| a + **v,
        1
    );
    assert_eq!((a, b), (3, 4));
    let (a, b) = reduce_many!(
        BTreeSet::from([2, 1]),
        |a, v: &i32| a + v,
        0,
        |a, v: &i32| a * 10 + v,
        0
    );
    assert_eq!((a, b), (3, 12));
    let source = [3, 4];
    let mut it = source.iter().copied();
    let (a, b) = reduce_many!(&mut it, |a, v: &i32| a + v, 0, |a, v: &i32| a + v, 1);
    assert_eq!((a, b), (7, 8));
    assert_eq!(it.next(), None);
}

#[test]
fn reduce_many_applies_the_folds_in_argument_order_per_element() {
    let log = RefCell::new(Vec::new());
    let log_of = |fold: i32, v: i32| log.borrow_mut().push((fold, v));
    let _ = reduce_many!(
        [10, 20],
        |a, v: &i32| {
            log_of(1, *v);
            a
        },
        0,
        |a, v: &i32| {
            log_of(2, *v);
            a
        },
        0,
        |a, v: &i32| {
            log_of(3, *v);
            a
        },
        0,
        |a, v: &i32| {
            log_of(4, *v);
            a
        },
        0,
        |a, v: &i32| {
            log_of(5, *v);
            a
        },
        0,
        |a, v: &i32| {
            log_of(6, *v);
            a
        },
        0,
        |a, v: &i32| {
            log_of(7, *v);
            a
        },
        0,
        |a, v: &i32| {
            log_of(8, *v);
            a
        },
        0,
    );
    let expected: Vec<(i32, i32)> = [10, 20]
        .into_iter()
        .flat_map(|v| (1..=8).map(move |fold| (fold, v)))
        .collect();
    assert_eq!(*log.borrow(), expected);
}

#[test]
fn reduce_many_evaluates_each_seed_and_the_source_once_in_order() {
    let log = RefCell::new(Vec::new());
    let note = |what: &'static str| log.borrow_mut().push(what);
    let (a, b) = reduce_many!(
        {
            note("source");
            vec![1]
        },
        |a, _: &i32| a,
        {
            note("seed1");
            0
        },
        |a, _: &i32| a,
        {
            note("seed2");
            0
        }
    );
    assert_eq!((a, b), (0, 0));
    assert_eq!(*log.borrow(), ["seed1", "seed2", "source"]);
}

#[test]
fn reduce_many_does_not_capture_the_callers_variables() {
    // Macro hygiene: `value` and `a1` here are the caller's, not the expansion's.
    let value = 100;
    let a1 = 1000;
    let (x, y) = reduce_many!(
        [1, 2],
        |a, v: &i32| a + v + value,
        0,
        |a, v: &i32| a + v + a1,
        0
    );
    assert_eq!((x, y), (203, 2003));
}

#[test]
fn reduce_many_traverses_a_once_only_source_once() {
    let nexts = std::rc::Rc::new(Cell::new(0));
    let source = support::counting::Probe {
        inner: [1, 2, 3].into_iter(),
        nexts: nexts.clone(),
    };
    let (a, b) = reduce_many!(source, |a, v: &i32| a + v, 0, |a, v: &i32| a * v, 1);
    assert_eq!((a, b), (6, 6));
    assert_eq!(nexts.get(), 4);
}

// ---------------------------------------------------------------- at

#[test]
fn at_counts_from_either_end() {
    let values = strings(&["a", "b", "c"]);
    assert_eq!(at(&values, 0), "a");
    assert_eq!(at(&values, 2), "c");
    assert_eq!(at(&values, -1), "c");
    assert_eq!(at(&values, -3), "a");
}

#[test]
fn at_returns_a_reference_into_the_slice() {
    let values = vec![1, 2];
    assert!(std::ptr::eq(at(&values, -1), &values[1]));
}

#[test]
fn at_on_the_boundaries_reports_the_index_asked_for() {
    let values = [1, 2, 3];
    for index in [3, 4, isize::MAX, -4, -5, isize::MIN] {
        let text = panic_text(|| {
            let _ = at(&values, index);
        });
        assert!(
            text.contains(&format!("index {index} out of range for length 3")),
            "{text}"
        );
    }
}

#[test]
fn at_on_an_empty_slice_is_always_out_of_range() {
    for index in [0, 1, -1, isize::MAX, isize::MIN] {
        let text = panic_text(|| {
            let _ = at::<i32>(&[], index);
        });
        assert!(
            text.contains(&format!("index {index} out of range")),
            "{text}"
        );
    }
}

#[test]
#[should_panic(expected = "index 1 out of range for length 1")]
fn at_past_a_single_element_panics() {
    let _ = at(&[1], 1);
}

// ---------------------------------------------------------------- counter

#[test]
fn counter_of_strings_is_probed_with_a_str() {
    let counts: HashMap<String, usize> = counter(strings(&["a", "b", "a"]));
    assert_eq!(counts.get("a"), Some(&2));
    assert_eq!(counts.get("b"), Some(&1));
    assert_eq!(counts.get("c"), None);
}

#[test]
fn counter_needs_no_clone() {
    let counts = counter(vec![Key(1), Key(2), Key(1)]);
    assert_eq!(counts[&Key(1)], 2);
    assert_eq!(counts[&Key(2)], 1);
    assert_eq!(counts.len(), 2);
}

#[test]
fn counter_takes_any_iterable() {
    assert_eq!(counter([1, 1, 2])[&1], 2);
    assert_eq!(counter(vec![1, 1, 2])[&2], 1);
    assert_eq!(counter("hello".chars())[&'l'], 2);
    assert_eq!(counter(BTreeSet::from([5, 5, 6]))[&5], 1);
    let source = strings(&["x", "x"]);
    assert_eq!(counter(source.iter())[&"x".to_string()], 2);
    assert_eq!(source.len(), 2);
    assert!(counter(Vec::<i32>::new()).is_empty());
}

#[test]
fn counter_agrees_with_an_ordered_count_of_a_seeded_sequence() {
    let values: Vec<i32> = (0..500_u64).map(|i| (i * i % 13) as i32).collect();
    let mut reference = BTreeMap::new();
    for v in &values {
        *reference.entry(*v).or_insert(0_usize) += 1;
    }
    let counts = counter(values);
    assert_eq!(counts.len(), reference.len());
    for (value, count) in reference {
        assert_eq!(counts[&value], count, "{value}");
    }
}

// ---------------------------------------------------------------- distinct

#[test]
fn distinct_of_non_copy_values_keeps_the_first_copy() {
    assert_eq!(
        distinct(strings(&["b", "a", "b", "c", "a"])),
        strings(&["b", "a", "c"])
    );
    let kept = distinct(vec![
        Tagged(1, "first"),
        Tagged(2, "two"),
        Tagged(1, "later"),
    ]);
    let tags: Vec<_> = kept.iter().map(|t| t.1).collect();
    assert_eq!(tags, ["first", "two"]);
}

#[test]
fn distinct_leaves_a_borrowed_input_alone() {
    let input = strings(&["a", "a", "b"]);
    let snapshot = input.clone();
    assert_eq!(distinct(input.iter().cloned()), strings(&["a", "b"]));
    assert_eq!(input, snapshot);
    let refs = distinct(input.iter());
    assert!(std::ptr::eq(refs[0], &input[0]));
}

#[test]
fn distinct_takes_any_iterable_without_a_size_hint() {
    assert_eq!(distinct([1, 1, 2]), vec![1, 2]);
    assert_eq!(
        distinct((0..6).filter(|x| x % 2 == 0).map(|x| x / 4)),
        vec![0, 1]
    );
    assert_eq!(distinct("aba".chars()).len(), 2);
    assert_eq!(distinct(VecDeque::from(vec![2, 2, 1])), vec![2, 1]);
}

#[test]
fn distinct_of_nothing_is_nothing() {
    assert!(distinct(Vec::<String>::new()).is_empty());
}

// ---------------------------------------------------------------- group_by

#[test]
fn group_by_keeps_each_group_in_input_order() {
    let groups = group_by(strings(&["ana", "bo", "cy", "dee"]), |s| s.len());
    assert_eq!(groups[&2], strings(&["bo", "cy"]));
    assert_eq!(groups[&3], strings(&["ana", "dee"]));
    assert_eq!(groups.len(), 2);
}

#[test]
fn group_by_needs_no_clone_of_the_elements() {
    let groups = group_by(vec![Key(1), Key(2), Key(3)], |k| k.0 % 2 == 0);
    assert_eq!(groups[&false].len(), 2);
    assert_eq!(groups[&true], vec![Key(2)]);
}

#[test]
fn group_by_with_a_string_key_is_probed_with_a_str() {
    let groups: HashMap<String, Vec<i32>> = group_by([1, 2, 3], |x| {
        (if x % 2 == 0 { "even" } else { "odd" }).to_string()
    });
    assert_eq!(groups.get("odd"), Some(&vec![1, 3]));
    assert_eq!(groups.get("even"), Some(&vec![2]));
}

#[test]
fn group_by_calls_the_key_once_per_element_in_order() {
    let mut seen = Vec::new();
    let groups = group_by(vec![5, 6, 7], |x| {
        seen.push(*x);
        0
    });
    assert_eq!(seen, [5, 6, 7]);
    assert_eq!(groups[&0], [5, 6, 7]);
}

#[test]
fn group_by_takes_any_iterable_and_a_stateful_key() {
    let mut toggle = false;
    let groups = group_by((1..=4).filter(|x| *x != 3), move |_| {
        toggle = !toggle;
        toggle
    });
    assert_eq!(groups[&true], [1, 4]);
    assert_eq!(groups[&false], [2]);
    assert!(group_by(Vec::<i32>::new(), |x| *x).is_empty());
}

#[test]
fn group_by_order_of_the_groups_is_only_what_the_map_gives() {
    // The doc promises no order, so only the contents are compared, by way of a sort.
    let groups = group_by(0..20, |x| x % 5);
    let ordered: BTreeMap<_, _> = groups.into_iter().collect();
    assert_eq!(ordered.keys().copied().collect::<Vec<_>>(), [0, 1, 2, 3, 4]);
    assert_eq!(ordered[&4], [4, 9, 14, 19]);
}

// ---------------------------------------------------------------- get_or

#[test]
fn get_or_returns_a_stored_falsy_value() {
    let mut numbers = HashMap::new();
    numbers.insert("zero", 0);
    assert_eq!(get_or(&numbers, "zero", 7), 0);
    let mut texts = HashMap::new();
    texts.insert("empty", String::new());
    assert_eq!(get_or(&texts, "empty", "x".to_string()), "");
    let mut lists = HashMap::new();
    lists.insert(1, Vec::<i32>::new());
    assert_eq!(get_or(&lists, &1, vec![9]), Vec::<i32>::new());
    let mut options: HashMap<&str, Option<i32>> = HashMap::new();
    options.insert("none", None);
    assert_eq!(get_or(&options, "none", Some(3)), None);
    let mut flags = HashMap::new();
    flags.insert("no", false);
    assert!(!get_or(&flags, "no", true));
}

#[test]
fn get_or_probes_a_string_map_with_a_str_and_a_string() {
    let mut by_name: HashMap<String, Vec<i32>> = HashMap::new();
    by_name.insert("ana".to_string(), vec![1, 2]);
    assert_eq!(get_or(&by_name, "ana", Vec::new()), vec![1, 2]);
    assert_eq!(get_or(&by_name, "bo", vec![0]), vec![0]);
    let key = "ana".to_string();
    assert_eq!(get_or(&by_name, key.as_str(), Vec::new()), vec![1, 2]);
    assert_eq!(get_or(&by_name, &key, Vec::new()), vec![1, 2]);
}

#[test]
fn get_or_leaves_the_map_as_it_was() {
    let mut map = HashMap::new();
    map.insert("a".to_string(), vec![1]);
    let snapshot = map.clone();
    let capacity = map.capacity();
    let _ = get_or(&map, "b", vec![2]);
    assert_eq!(map, snapshot);
    assert_eq!(map.capacity(), capacity);
}

#[test]
fn get_or_works_with_any_hasher() {
    let mut map: HashMap<&str, i32, BuildHasherDefault<DefaultHasher>> = HashMap::default();
    map.insert("a", 1);
    assert_eq!(get_or(&map, "a", 9), 1);
    assert_eq!(get_or(&map, "b", 9), 9);
}

#[test]
fn get_or_with_a_non_copy_key_and_value() {
    let mut map = HashMap::new();
    map.insert(Tagged(1, "a"), Key(5));
    #[derive(Clone, Debug, PartialEq)]
    struct Value(u8);
    let mut values = HashMap::new();
    values.insert(Tagged(1, "a"), Value(5));
    assert_eq!(get_or(&values, &Tagged(1, "other tag"), Value(0)), Value(5));
    assert_eq!(get_or(&values, &Tagged(2, "a"), Value(0)), Value(0));
    assert_eq!(map.len(), 1);
}

#[test]
fn get_or_clones_on_a_hit_and_only_moves_the_fallback_on_a_miss() {
    let mut map = HashMap::new();
    map.insert(1, Counted(7));
    counting::reset();
    assert_eq!(get_or(&map, &1, Counted(0)).0, 7);
    assert_eq!(counting::clones(), 1);
    counting::reset();
    assert_eq!(get_or(&map, &2, Counted(0)).0, 0);
    assert_eq!(counting::clones(), 0);
}

// ---------------------------------------------------------------- merge

#[test]
fn merge_of_strings_and_other_iterables() {
    assert_eq!(
        merge(strings(&["a", "c"]), strings(&["b", "d"])),
        strings(&["a", "b", "c", "d"])
    );
    assert_eq!(merge([1, 3], vec![2]), vec![1, 2, 3]);
    assert_eq!(
        merge(BTreeSet::from([3, 1]), VecDeque::from(vec![2, 4])),
        vec![1, 2, 3, 4]
    );
    assert_eq!(
        merge("ace".chars(), "bd".chars()),
        vec!['a', 'b', 'c', 'd', 'e']
    );
    assert_eq!(
        merge((0..6).filter(|x| x % 2 == 0), (0..6).filter(|x| x % 2 == 1)),
        (0..6).collect::<Vec<_>>()
    );
}

#[test]
fn merge_of_borrowed_slices_holds_references_and_leaves_them() {
    let a = strings(&["a", "c"]);
    let b = strings(&["b"]);
    let merged = merge(a.iter(), b.iter());
    assert_eq!(merged.len(), 3);
    assert!(std::ptr::eq(merged[0], &a[0]));
    assert!(std::ptr::eq(merged[1], &b[0]));
    assert_eq!(a, strings(&["a", "c"]));
    assert_eq!(b, strings(&["b"]));
}

#[test]
fn merge_keeps_ties_with_the_side_they_came_from() {
    let a = vec![Tagged(1, "a1"), Tagged(1, "a2"), Tagged(2, "a3")];
    let b = vec![Tagged(1, "b1"), Tagged(2, "b2"), Tagged(2, "b3")];
    let tags: Vec<_> = merge(a, b).into_iter().map(|t| t.1).collect();
    assert_eq!(tags, ["a1", "a2", "b1", "a3", "b2", "b3"]);
}

#[test]
fn merge_needs_no_clone() {
    #[derive(Debug, PartialEq, Eq, PartialOrd, Ord)]
    struct NotClone(i32);
    let merged = merge(vec![NotClone(1)], vec![NotClone(0)]);
    assert_eq!(merged, vec![NotClone(0), NotClone(1)]);
}

#[test]
fn merge_of_empties() {
    assert!(merge(Vec::<String>::new(), Vec::new()).is_empty());
    assert_eq!(merge(strings(&["a"]), Vec::new()), strings(&["a"]));
    assert_eq!(merge(Vec::new(), strings(&["a"])), strings(&["a"]));
}

#[test]
fn merge_of_unsorted_input_keeps_every_element_and_does_not_panic() {
    let a = [5, 1, 9];
    let b = [8, 2];
    let mut merged = merge(a.iter().copied(), b.iter().copied());
    merged.sort_unstable();
    assert_eq!(merged, [1, 2, 5, 8, 9]);
}

// ---------------------------------------------------------------- smallest and largest

fn reference_smallest<T: Ord + Clone>(values: &[T], k: usize) -> Vec<T> {
    let mut all = values.to_vec();
    all.sort();
    all.into_iter().take(k).collect()
}

#[test]
fn smallest_and_largest_of_strings() {
    let words = strings(&["pear", "fig", "apple", "kiwi"]);
    assert_eq!(smallest(&words, 2), strings(&["apple", "fig"]));
    assert_eq!(largest(&words, 2), strings(&["pear", "kiwi"]));
    assert_eq!(words, strings(&["pear", "fig", "apple", "kiwi"]));
}

#[test]
fn smallest_and_largest_at_the_boundaries_of_k() {
    let values = [3, 1, 2];
    assert_eq!(smallest(&values, 0), Vec::<i32>::new());
    assert_eq!(largest(&values, 0), Vec::<i32>::new());
    assert_eq!(smallest(&values, 3), [1, 2, 3]);
    assert_eq!(largest(&values, 3), [3, 2, 1]);
    assert_eq!(smallest(&values, 4), [1, 2, 3]);
    assert_eq!(largest(&values, usize::MAX), [3, 2, 1]);
    assert_eq!(smallest::<i32>(&[], 5), Vec::<i32>::new());
    assert_eq!(largest::<i32>(&[], 0), Vec::<i32>::new());
}

#[test]
fn smallest_and_largest_agree_with_a_full_sort_over_a_seeded_range() {
    let mut state = 0x9e37_79b9_7f4a_7c15u64;
    for n in 0..60usize {
        let values: Vec<i32> = (0..n)
            .map(|_| {
                state ^= state << 13;
                state ^= state >> 7;
                state ^= state << 17;
                (state % 7) as i32
            })
            .collect();
        for k in 0..=n + 1 {
            let expected = reference_smallest(&values, k);
            assert_eq!(smallest(&values, k), expected, "n {n} k {k}");
            let mut biggest = values.clone();
            biggest.sort_by(|a, b| b.cmp(a));
            biggest.truncate(k);
            assert_eq!(largest(&values, k), biggest, "n {n} k {k}");
        }
    }
}

#[test]
fn smallest_and_largest_keep_the_input_as_it_was() {
    let values = vec![Tagged(2, "b"), Tagged(1, "a"), Tagged(2, "c")];
    let _ = smallest(&values, 1);
    let _ = largest(&values, 1);
    let tags: Vec<_> = values.iter().map(|t| t.1).collect();
    assert_eq!(tags, ["b", "a", "c"]);
}

// ---------------------------------------------------------------- minmax

#[test]
fn minmax_of_strings_and_iterables() {
    assert_eq!(
        minmax(strings(&["b", "a", "c"])),
        Some(("a".to_string(), "c".to_string()))
    );
    assert_eq!(minmax("banana".chars()), Some(('a', 'n')));
    assert_eq!(minmax(BTreeSet::from([3, 1, 2])), Some((1, 3)));
    let values = strings(&["x", "y"]);
    let (lo, hi) = minmax(values.iter()).unwrap();
    assert!(std::ptr::eq(lo, &values[0]) && std::ptr::eq(hi, &values[1]));
    let mut once = [4, 8, 1, 6].into_iter();
    assert_eq!(minmax(&mut once), Some((1, 8)));
    assert_eq!(once.next(), None);
}

#[test]
fn minmax_of_nothing_is_none_and_of_one_is_that_element_twice() {
    assert_eq!(minmax(Vec::<String>::new()), None);
    assert_eq!(minmax([7]), Some((7, 7)));
    assert_eq!(
        minmax(strings(&["a"])),
        Some(("a".to_string(), "a".to_string()))
    );
}

#[test]
fn minmax_gives_the_first_of_each_tie() {
    let values = [
        Tagged(3, "first3"),
        Tagged(1, "first1"),
        Tagged(3, "later3"),
        Tagged(1, "later1"),
    ];
    let (lo, hi) = minmax(values).unwrap();
    assert_eq!((lo.1, hi.1), ("first1", "first3"));
}

#[test]
fn minmax_at_the_limits_of_the_type() {
    assert_eq!(minmax([i32::MAX, i32::MIN]), Some((i32::MIN, i32::MAX)));
    assert_eq!(minmax([u8::MAX; 3]), Some((u8::MAX, u8::MAX)));
}

// ---------------------------------------------------------------- zip_longest

#[test]
fn zip_longest_of_strings_fills_the_shorter_side() {
    let pairs = zip_longest(strings(&["a", "b"]), strings(&["x"]), "-".to_string());
    assert_eq!(
        pairs,
        vec![
            ("a".to_string(), "x".to_string()),
            ("b".to_string(), "-".to_string())
        ]
    );
    let pairs = zip_longest(strings(&["a"]), strings(&["x", "y", "z"]), "-".to_string());
    assert_eq!(pairs.len(), 3);
    assert_eq!(pairs[2], ("-".to_string(), "z".to_string()));
}

#[test]
fn zip_longest_takes_any_iterable_on_each_side() {
    let pairs = zip_longest([1, 2].iter().copied(), vec![3], 0);
    assert_eq!(pairs, [(1, 3), (2, 0)]);
    let pairs = zip_longest((0..2).filter(|_| true), BTreeSet::from([5, 6, 7]), 9);
    assert_eq!(pairs, [(0, 5), (1, 6), (9, 7)]);
    assert_eq!(
        zip_longest("ab".chars(), "z".chars(), '_'),
        [('a', 'z'), ('b', '_')]
    );
}

#[test]
fn zip_longest_of_equal_lengths_never_fills_and_of_empties_is_empty() {
    let pairs = zip_longest(vec![1, 2], vec![3, 4], 0);
    assert_eq!(pairs, [(1, 3), (2, 4)]);
    assert!(zip_longest(Vec::<String>::new(), Vec::new(), String::new()).is_empty());
    assert_eq!(zip_longest(Vec::new(), vec![1], 0), [(0, 1)]);
    assert_eq!(zip_longest(vec![1], Vec::new(), 0), [(1, 0)]);
}

#[test]
fn zip_longest_leaves_borrowed_inputs_alone_and_the_fill_is_used_as_given() {
    let a = strings(&["a"]);
    let b = strings(&["b", "c"]);
    let fill = "fill".to_string();
    let pairs = zip_longest(a.iter().cloned(), b.iter().cloned(), fill.clone());
    assert_eq!(pairs[1], (fill, "c".to_string()));
    assert_eq!(a, strings(&["a"]));
    assert_eq!(b, strings(&["b", "c"]));
}

#[test]
fn hash_sets_pass_through_the_iterable_functions() {
    let set: HashSet<i32> = HashSet::from([1, 2, 3]);
    let mut listed = distinct(set.iter().copied());
    listed.sort_unstable();
    assert_eq!(listed, [1, 2, 3]);
    assert_eq!(counter(set.clone()).len(), 3);
    let (lo, hi) = minmax(set).unwrap();
    assert_eq!((lo, hi), (1, 3));
}
