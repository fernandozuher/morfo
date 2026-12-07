//! Reads stdin through morfo the way a program would, one scenario per run, and prints what it
//! got in `Debug` form. Driven by tests/io_process.rs, tests/io_hostile.rs and
//! tests/fuzz_reader.rs; `iodriver.rs` beside it belongs to the shared fixtures.

use std::alloc::{GlobalAlloc, Layout, System};
use std::collections::{BTreeMap, BTreeSet, HashSet, VecDeque};
use std::fmt::Debug;
use std::sync::atomic::{AtomicUsize, Ordering};

/// Tracks the bytes live at once, for `println`'s "O(1) extra memory" (io-output.md), and
/// counts the allocations, for the readers' "no allocation per token".
struct Tracking;

static LIVE: AtomicUsize = AtomicUsize::new(0);
static PEAK: AtomicUsize = AtomicUsize::new(0);
static ALLOCATIONS: AtomicUsize = AtomicUsize::new(0);

unsafe impl GlobalAlloc for Tracking {
    unsafe fn alloc(&self, layout: Layout) -> *mut u8 {
        ALLOCATIONS.fetch_add(1, Ordering::Relaxed);
        let now = LIVE.fetch_add(layout.size(), Ordering::Relaxed) + layout.size();
        PEAK.fetch_max(now, Ordering::Relaxed);
        unsafe { System.alloc(layout) }
    }

    unsafe fn dealloc(&self, ptr: *mut u8, layout: Layout) {
        LIVE.fetch_sub(layout.size(), Ordering::Relaxed);
        unsafe { System.dealloc(ptr, layout) }
    }
}

#[global_allocator]
static TRACKING: Tracking = Tracking;

fn show<T: Debug>(value: T) {
    std::println!("{value:?}");
}

fn scalar(name: &str) -> bool {
    macro_rules! arms {
        ($($t:ty),* $(,)?) => {
            match name {
                $(concat!("read:", stringify!($t)) => show(morfo::read::<$t>()),)*
                _ => return false,
            }
        };
    }
    arms!(
        i8, i16, i32, i64, i128, isize, u8, u16, u32, u64, u128, usize, f32, f64, bool, char,
        String
    );
    true
}

/// Display that is not a number or a string, for `print`, `print_sep` and `println`.
struct Point(i32, i32);

impl std::fmt::Display for Point {
    fn fmt(&self, f: &mut std::fmt::Formatter<'_>) -> std::fmt::Result {
        write!(f, "({},{})", self.0, self.1)
    }
}

/// A small program the seed picks; the seed is the first argument, and every operation prints.
fn fuzz_program(seed: u64) {
    let mut state = seed.wrapping_mul(0x9E37_79B9_7F4A_7C15) | 1;
    for _ in 0..64 {
        state ^= state << 13;
        state ^= state >> 7;
        state ^= state << 17;
        match state % 8 {
            0 => show(morfo::read::<i32>()),
            1 => show(morfo::read::<String>()),
            2 => show(morfo::read_ln::<Vec<i64>, i64>()),
            3 => show(morfo::read_ln::<Vec<String>, String>()),
            4 => morfo::skip_input(),
            5 => morfo::skip_input_ln(),
            6 => show(morfo::read_n::<Vec<u8>, u8>(2)),
            _ => show(morfo::read_iter::<f64>(1).next()),
        }
    }
}

fn run(scenario: &str) {
    if scalar(scenario) {
        return;
    }
    if let Some((name, number)) = scenario.split_once(':') {
        let n = number.parse::<usize>();
        match (name, n) {
            ("read_n", Ok(n)) => show(morfo::read_n::<Vec<i32>, i32>(n)),
            ("read_n_bytes", Ok(n)) => show(morfo::read_n::<Vec<u8>, u8>(n).len()),
            ("read_n_strings", Ok(n)) => show(morfo::read_n::<Vec<String>, String>(n).len()),
            ("read_n_set", Ok(n)) => show(morfo::read_n::<BTreeSet<i32>, i32>(n).len()),
            ("read_iter_first", Ok(n)) => show(morfo::read_iter::<i32>(n).next()),
            ("skip_n", Ok(n)) => {
                morfo::skip_input_n(n);
                show(morfo::read::<String>());
            }
            ("println_lazy", Ok(n)) => {
                morfo::println((0..n).map(|i| i % 10));
                eprintln!("peak {}", PEAK.load(Ordering::Relaxed));
            }
            ("fuzz", Ok(seed)) => fuzz_program(seed as u64),
            // The sum on stdout, and on stderr how many times each reader allocated.
            ("allocations_read", Ok(n)) => {
                let before = ALLOCATIONS.load(Ordering::Relaxed);
                let sum: i64 = (0..n).map(|_| morfo::read::<i64>()).sum();
                let made = ALLOCATIONS.load(Ordering::Relaxed) - before;
                show(sum);
                eprintln!("allocations {made}");
            }
            ("allocations_read_n", Ok(n)) => {
                let before = ALLOCATIONS.load(Ordering::Relaxed);
                let values = morfo::read_n::<Vec<i64>, i64>(n);
                let made = ALLOCATIONS.load(Ordering::Relaxed) - before;
                show(values.iter().sum::<i64>());
                eprintln!("allocations {made}");
            }
            ("allocations_read_iter", Ok(n)) => {
                let before = ALLOCATIONS.load(Ordering::Relaxed);
                let sum: f64 = morfo::read_iter::<f64>(n).sum();
                let made = ALLOCATIONS.load(Ordering::Relaxed) - before;
                show(sum);
                eprintln!("allocations {made}");
            }
            ("allocations_skip_n", Ok(n)) => {
                let before = ALLOCATIONS.load(Ordering::Relaxed);
                morfo::skip_input_n(n);
                let made = ALLOCATIONS.load(Ordering::Relaxed) - before;
                show(morfo::read::<String>());
                eprintln!("allocations {made}");
            }
            _ => panic!("no such scenario: {scenario}"),
        }
        return;
    }
    match scenario {
        "many2" => show(morfo::read_many::<(i32, String)>()),
        "many3" => show(morfo::read_many::<(i32, f64, char)>()),
        "many4" => show(morfo::read_many::<(u8, i16, u32, i64)>()),
        "many5" => show(morfo::read_many::<(String, bool, i128, u128, isize)>()),
        "many6" => show(morfo::read_many::<(i32, i32, i32, i32, i32, i32)>()),
        "many7" => show(morfo::read_many::<(char, char, char, f32, f64, i8, u8)>()),
        "many8" => show(morfo::read_many::<(i8, u8, i16, u16, i32, u32, i64, u64)>()),

        "read_n_deque" => show(morfo::read_n::<VecDeque<i32>, i32>(3)),
        "read_n_btree" => show(morfo::read_n::<BTreeSet<i32>, i32>(4)),
        "read_n_hash" => {
            let set: HashSet<i32> = morfo::read_n(4);
            show(set.into_iter().collect::<BTreeSet<_>>());
        }
        "read_n_string" => show(morfo::read_n::<String, char>(3)),
        "read_n_then_read" => {
            show(morfo::read_n::<Vec<i32>, i32>(0));
            show(morfo::read::<i32>());
        }
        "read_iter_all" => show(morfo::read_iter::<i32>(3).collect::<Vec<_>>()),
        "read_iter_zero" => {
            show(morfo::read_iter::<i32>(0).count());
            show(morfo::read::<i32>());
        }
        // Nothing is read at the call: the plain read takes the first token.
        "read_iter_interleaved" => {
            let mut it = morfo::read_iter::<i32>(3);
            show(morfo::read::<i32>());
            show(it.next());
            show(morfo::read::<i32>());
            show(it.next());
            show(it.next());
            show(it.next());
        }
        "read_iter_stop_early" => {
            let first: Vec<i32> = morfo::read_iter::<i32>(1000).take(2).collect();
            show(first);
            show(morfo::read::<String>());
        }
        "read_iter_never_consumed" => {
            let _lazy = morfo::read_iter::<i32>(5);
            show(morfo::read::<String>());
        }

        "read_ln_vec" => show(morfo::read_ln::<Vec<i32>, i32>()),
        "read_ln_deque" => show(morfo::read_ln::<VecDeque<u8>, u8>()),
        "read_ln_btree" => show(morfo::read_ln::<BTreeSet<i32>, i32>()),
        "read_ln_strings" => show(morfo::read_ln::<Vec<String>, String>()),
        "read_ln_chars" => show(morfo::read_ln::<String, char>()),
        "read_ln_then_read" => {
            show(morfo::read_ln::<Vec<i32>, i32>());
            show(morfo::read::<i32>());
        }
        "read_ln_iter_sum" => show(morfo::read_ln_iter::<i32>().sum::<i32>()),
        "read_ln_iter_values" => show(morfo::read_ln_iter::<f64>().collect::<Vec<_>>()),
        "read_ln_iter_two_lines" => {
            show(morfo::read_ln_iter::<i32>().collect::<Vec<_>>());
            show(morfo::read_ln_iter::<i32>().collect::<Vec<_>>());
        }

        "skip" => {
            morfo::skip_input();
            show(morfo::read::<String>());
        }
        "skip_alone" => morfo::skip_input(),
        "skip_ln" => {
            morfo::skip_input_ln();
            show(morfo::read::<String>());
        }
        "skip_ln_alone" => morfo::skip_input_ln(),

        "print_ints" => morfo::print(&[1, -2, 3]),
        "print_one" => morfo::print(&["only"]),
        "print_strings" => morfo::print(&["a b".to_string(), "c".to_string()]),
        "print_floats" => morfo::print(&[1.5, -0.25, 1e21]),
        "print_chars" => morfo::print(&['x', 'é']),
        "print_display" => morfo::print(&[Point(1, 2), Point(-3, 4)]),
        "print_empty" => morfo::print::<i32>(&[]),
        "print_sep_ints" => morfo::print_sep(&[1, 2, 3], ", "),
        "print_sep_empty_sep" => morfo::print_sep(&[1, 2, 3], ""),
        "print_sep_newline" => morfo::print_sep(&["a", "b"], "\n"),
        "print_sep_unicode" => morfo::print_sep(&[1, 2], "→é"),
        "print_sep_empty_values" => morfo::print_sep::<i32>(&[], ", "),
        "print_sep_one" => morfo::print_sep(&[9], ", "),

        "println_slice" => {
            let slice: &[i32] = &[1, 2, 3];
            morfo::println(slice);
        }
        "println_vec" => morfo::println(vec!["a".to_string(), "b".to_string()]),
        "println_range" => morfo::println(4..7),
        "println_adaptor" => morfo::println([1, 2].iter().map(|x| x * 10)),
        "println_map_values" => {
            let map = BTreeMap::from([(1, "one"), (2, "two")]);
            morfo::println(map.values());
        }
        "println_floats" => morfo::println([0.5, -1.25]),
        "println_display" => morfo::println([Point(0, 0)]),
        "println_empty" => morfo::println(Vec::<i32>::new()),
        "println_echoes_input" => morfo::println(morfo::read_iter::<i32>(3)),
        "output_order" => {
            std::print!("a");
            morfo::println([1, 2]);
            std::print!("b");
            morfo::print(&[3]);
            std::println!("c");
            morfo::println(Vec::<i32>::new());
            morfo::print_sep(&[4, 5], "-");
            morfo::println([6]);
        }
        "print_after_read" => {
            let n = morfo::read::<usize>();
            let v: Vec<i32> = morfo::read_n(n);
            morfo::print(&v);
            morfo::println(v.iter().rev());
        }
        "println_panicking_iterator" => {
            morfo::println((0..3).inspect(|i| assert!(*i < 2, "the iterator gave up")));
        }
        "println_broken_pipe" => {
            morfo::skip_input();
            morfo::println(std::iter::repeat_n(1, 200_000));
        }
        "print_broken_pipe" => {
            morfo::skip_input();
            morfo::print(&[1]);
        }

        "fuzz_tokens" => loop {
            show(morfo::read::<String>());
        },
        "fuzz_ints" => loop {
            show(morfo::read::<i32>());
        },
        "fuzz_lines" => loop {
            show(morfo::read_ln::<Vec<String>, String>());
        },
        _ => panic!("no such scenario: {scenario}"),
    }
}

fn main() {
    let scenario = std::env::args().nth(1).expect("a scenario");
    run(&scenario);
}
