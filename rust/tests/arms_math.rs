//! gcd, lcm, Integer and mod_pow at every integer width. Expected values are hand-derived
//! from docs/modules/math.md or come from the reference below, which uses another algorithm:
//! a binary gcd, and a bitwise double-and-add product where the library takes a u128 one.

use morfo::{Integer, ModPow, gcd, lcm, mod_pow};
use std::fmt::Debug;
use std::marker::PhantomData;
use std::panic::{AssertUnwindSafe, catch_unwind};

fn reference_gcd(mut a: u128, mut b: u128) -> u128 {
    if a == 0 {
        return b;
    }
    if b == 0 {
        return a;
    }
    let shift = (a | b).trailing_zeros();
    a >>= a.trailing_zeros();
    loop {
        b >>= b.trailing_zeros();
        if a > b {
            std::mem::swap(&mut a, &mut b);
        }
        b -= a;
        if b == 0 {
            return a << shift;
        }
    }
}

/// `a` times `b` mod `m` for `a`, `b` below `m`, adding and doubling, not multiplying.
fn add_mul(mut a: u128, mut b: u128, m: u128) -> u128 {
    let mut total = 0u128;
    while b != 0 {
        if b & 1 == 1 {
            total = (total + a) % m;
        }
        a = (a + a) % m;
        b >>= 1;
    }
    total
}

/// `base`^`exp` mod `m` from the high bit down, for residues below 2^64.
fn reference_pow(base: u128, exp: u128, m: u128) -> u128 {
    let mut result = 1 % m;
    for bit in (0..128).rev() {
        result = add_mul(result, result, m);
        if exp >> bit & 1 == 1 {
            result = add_mul(result, base, m);
        }
    }
    result
}

struct Rng(u64);

impl Rng {
    fn next(&mut self) -> u64 {
        self.0 ^= self.0 << 13;
        self.0 ^= self.0 >> 7;
        self.0 ^= self.0 << 17;
        self.0
    }

    fn wide(&mut self) -> u128 {
        (self.next() as u128) << 64 | self.next() as u128
    }
}

/// A value of the given number of bits, biased towards the limits, where the bugs are.
fn sample(rng: &mut Rng, bits: u32) -> u128 {
    let top = u128::MAX >> (128 - bits);
    match rng.next() % 6 {
        0 => 0,
        1 => 1,
        2 => top,
        3 => top - (rng.next() % 3) as u128,
        4 => 1u128 << (rng.next() as u32 % bits),
        _ => rng.wide() & top,
    }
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

/// A `T` the `Integer` constants and steps of one width answer for.
fn check_integer_trait<T: Integer + PartialEq + Debug>(zero: T, one: T, two: T, three: T, six: T) {
    assert_eq!(T::ZERO, zero);
    assert_eq!(T::ONE, one);
    assert!(T::ZERO.is_zero());
    assert!(!T::ONE.is_zero());
    assert!(T::ONE.is_one());
    assert!(!T::ZERO.is_one());
    assert_eq!(T::gcd2(six, two), two);
    assert_eq!(T::gcd2(two, three), one);
    assert_eq!(T::gcd2(zero, six), six);
    assert_eq!(T::lcm2(two, three), six);
    assert_eq!(T::lcm2(six, three), six);
    assert_eq!(T::lcm2(zero, six), zero);
    assert_eq!(T::lcm2(six, zero), zero);
}

macro_rules! width_tests {
    ($($modname:ident: $t:ty, $bits:expr, $signed:expr;)*) => { $(
        mod $modname {
            use super::*;

            const BITS: u32 = $bits;

            /// The magnitude of a value, as the reference works on magnitudes.
            fn mag(v: $t) -> u128 {
                if $signed { (v as i128).unsigned_abs() } else { v as u128 }
            }

            fn sampled(rng: &mut Rng) -> $t {
                sample(rng, BITS) as $t
            }

            /// One step of the lcm from the doc: `a / g * b`, wrapped to the type.
            fn lcm_step(a: $t, b: $t) -> $t {
                if a == 0 || b == 0 {
                    return 0;
                }
                let g = reference_gcd(mag(a), mag(b));
                let wrapped = (mag(a) / g).wrapping_mul(mag(b)) as $t;
                if $signed { (wrapped as i128).unsigned_abs() as $t } else { wrapped }
            }

            #[test]
            fn empty_and_single_inputs() {
                assert_eq!(gcd(Vec::<$t>::new()), 0);
                assert_eq!(lcm(Vec::<$t>::new()), 1);
                assert_eq!(gcd([0 as $t]), 0);
                assert_eq!(lcm([0 as $t]), 0);
                assert_eq!(gcd([<$t>::MAX]), <$t>::MAX);
                assert_eq!(lcm([<$t>::MAX]), <$t>::MAX);
            }

            #[test]
            fn zeros() {
                assert_eq!(gcd([0 as $t, 6]), 6);
                assert_eq!(gcd([6 as $t, 0]), 6);
                assert_eq!(lcm([6 as $t, 0]), 0);
                assert_eq!(lcm([0 as $t, 6]), 0);
                assert_eq!(gcd([<$t>::MAX, 0, <$t>::MAX]), <$t>::MAX);
            }

            #[test]
            fn the_maximum_with_itself_and_a_factor() {
                assert_eq!(gcd([<$t>::MAX, <$t>::MAX]), <$t>::MAX);
                assert_eq!(lcm([<$t>::MAX, <$t>::MAX]), <$t>::MAX);
                assert_eq!(lcm([<$t>::MAX, 1]), <$t>::MAX);
                assert_eq!(gcd([<$t>::MAX, 1]), 1);
            }

            #[test]
            fn every_input_shape_takes_ownership_or_a_borrowed_copy() {
                let values: Vec<$t> = vec![4, 6];
                assert_eq!(gcd(values.iter().copied()), 2);
                assert_eq!(lcm(values.iter().copied()), 12);
                assert_eq!(gcd(values.clone()), 2);
                assert_eq!(lcm(values), 12);
            }

            #[test]
            fn gcd_stops_at_a_prefix_of_one() {
                let mut it = [6 as $t, 35, 100, 7].into_iter();
                assert_eq!(gcd(&mut it), 1);
                assert_eq!(it.collect::<Vec<$t>>(), vec![100, 7]);
            }

            #[test]
            fn lcm_stops_at_the_first_zero() {
                let mut it = [2 as $t, 0, 100, 7].into_iter();
                assert_eq!(lcm(&mut it), 0);
                assert_eq!(it.collect::<Vec<$t>>(), vec![100, 7]);
            }

            #[test]
            fn random_pairs_and_triples_agree_with_the_reference() {
                let seed = 0x1234_5678_9abc_def0u64.wrapping_mul(BITS as u64 + 1);
                let mut rng = Rng(seed);
                for _ in 0..3000 {
                    let (a, b, c) = (sampled(&mut rng), sampled(&mut rng), sampled(&mut rng));
                    let g2 = reference_gcd(reference_gcd(mag(a), mag(b)), mag(c));
                    assert_eq!(gcd([a, b, c]), g2 as $t, "seed {seed:#x}: gcd {a} {b} {c}");
                    let l = lcm_step(lcm_step(lcm_step(1, a), b), c);
                    assert_eq!(lcm([a, b, c]), l, "seed {seed:#x}: lcm {a} {b} {c}");
                }
            }

            #[test]
            fn the_integer_trait_directly() {
                check_integer_trait::<$t>(0, 1, 2, 3, 6);
            }

            #[test]
            fn the_trait_steps_match_the_reference() {
                let mut rng = Rng(0xfeed_face_cafe_beefu64.wrapping_add(BITS as u64));
                for _ in 0..2000 {
                    let (a, b) = (sampled(&mut rng), sampled(&mut rng));
                    assert_eq!(<$t as Integer>::gcd2(a, b), reference_gcd(mag(a), mag(b)) as $t);
                    assert_eq!(<$t as Integer>::lcm2(a, b), lcm_step(a, b));
                }
            }
        }
    )* };
}

width_tests! {
    i8_: i8, 8, true;
    i16_: i16, 16, true;
    i32_: i32, 32, true;
    i64_: i64, 64, true;
    i128_: i128, 128, true;
    isize_: isize, 64, true;
    u8_: u8, 8, false;
    u16_: u16, 16, false;
    u32_: u32, 32, false;
    u64_: u64, 64, false;
    u128_: u128, 128, false;
    usize_: usize, 64, false;
}

macro_rules! signed_minimum_tests {
    ($($modname:ident: $t:ty;)*) => { $(
        mod $modname {
            const MIN: $t = <$t>::MIN;

            use morfo::{gcd, lcm};

            #[test]
            fn gcd_of_the_minimum_is_its_own_value() {
                // math.md: never negative, except the signed minimum, which keeps its value.
                assert_eq!(gcd([MIN]), MIN);
                assert_eq!(gcd([MIN, MIN]), MIN);
                assert_eq!(gcd([MIN, 0]), MIN);
                assert_eq!(gcd([0, MIN]), MIN);
            }

            #[test]
            fn gcd_with_minus_one_is_one_and_does_not_divide_by_it() {
                // MIN % -1 traps at the machine level; the doc promises the 0 is supplied.
                assert_eq!(gcd([MIN, -1]), 1);
                assert_eq!(gcd([-1, MIN]), 1);
                assert_eq!(gcd([-1 as $t]), 1);
            }

            #[test]
            fn gcd_with_a_power_of_two_is_that_power() {
                assert_eq!(gcd([MIN, 2]), 2);
                assert_eq!(gcd([MIN, -4]), 4);
                assert_eq!(gcd([MIN, <$t>::MAX]), 1);
            }

            #[test]
            fn every_sign_mix_gives_the_positive_gcd() {
                assert_eq!(gcd([-4 as $t, 6, 10]), 2);
                assert_eq!(gcd([-6 as $t, -9]), 3);
                assert_eq!(gcd([6 as $t, -9]), 3);
            }

            #[test]
            fn lcm_of_negatives_is_positive() {
                assert_eq!(lcm([-2 as $t, 3]), 6);
                assert_eq!(lcm([-2 as $t, -3]), 6);
                assert_eq!(lcm([2 as $t, -3]), 6);
            }

            #[test]
            fn lcm_involving_the_minimum_wraps_and_keeps_its_value() {
                // The true lcm of MIN and -1 is 2^(w-1), one past MAX: it wraps to MIN.
                assert_eq!(lcm([MIN]), MIN);
                assert_eq!(lcm([MIN, 1]), MIN);
                assert_eq!(lcm([MIN, -1]), MIN);
                assert_eq!(lcm([-1, MIN]), MIN);
                assert_eq!(lcm([MIN, MIN]), MIN);
                assert_eq!(lcm([MIN, 0]), 0);
            }
        }
    )* };
}

signed_minimum_tests! {
    min_i8: i8;
    min_i16: i16;
    min_i32: i32;
    min_i64: i64;
    min_i128: i128;
    min_isize: isize;
}

#[test]
fn gcd_of_every_pair_of_8_bit_values_matches_the_reference() {
    for a in i8::MIN..=i8::MAX {
        for b in i8::MIN..=i8::MAX {
            let expected =
                reference_gcd(a.unsigned_abs() as u128, b.unsigned_abs() as u128) as u8 as i8;
            assert_eq!(gcd([a, b]), expected, "gcd {a} {b}");
        }
    }
    for a in 0..=u8::MAX {
        for b in 0..=u8::MAX {
            assert_eq!(gcd([a, b]) as u128, reference_gcd(a as u128, b as u128));
        }
    }
}

#[test]
fn lcm_of_every_pair_of_8_bit_values_matches_the_reference() {
    for a in i8::MIN..=i8::MAX {
        for b in i8::MIN..=i8::MAX {
            let true_lcm = if a == 0 || b == 0 {
                0
            } else {
                let g = reference_gcd(a.unsigned_abs() as u128, b.unsigned_abs() as u128);
                (a.unsigned_abs() as u128 / g) * b.unsigned_abs() as u128
            };
            let expected = (true_lcm as u8 as i8).wrapping_abs();
            assert_eq!(lcm([a, b]), expected, "lcm {a} {b}");
        }
    }
    for a in 0..=u8::MAX {
        for b in 0..=u8::MAX {
            let true_lcm = if a == 0 || b == 0 {
                0
            } else {
                a as u128 / reference_gcd(a as u128, b as u128) * b as u128
            };
            assert_eq!(lcm([a, b]) as u128, true_lcm & 0xff, "lcm {a} {b}");
        }
    }
}

#[test]
fn lcm_past_each_width_wraps_instead_of_panicking() {
    // Worked by hand: the true lcm is a * b, the two being coprime, then truncated; the sign
    // row still applies to the wrapped value, so a truncation that lands negative is negated.
    assert_eq!(lcm([200u8, 201]), (200u32 * 201) as u8);
    assert_eq!(
        lcm([46_341i32, 46_342]),
        ((46_341i64 * 46_342) as i32).abs()
    );
    assert_eq!(
        lcm([u64::MAX, u64::MAX - 1]),
        ((u64::MAX as u128) * (u64::MAX as u128 - 1)) as u64
    );
    // 2^127 and 3: 3 * 2^127 = 2^128 + 2^127, which is 2^127 mod 2^128.
    assert_eq!(lcm([1u128 << 127, 3]), 1u128 << 127);
    // 2^126 and 3: 3 * 2^126 wraps to -2^126 in an i128, and the sign row makes it positive.
    assert_eq!(lcm([1i128 << 126, 3]), 1i128 << 126);
}

#[test]
fn lcm_multiplies_after_dividing_so_a_representable_answer_is_exact() {
    // The doc's overflow containment: a * b overflows here, a / g * b does not.
    assert_eq!(lcm([i32::MAX, i32::MAX]), i32::MAX);
    assert_eq!(lcm([1i32 << 30, 1 << 29]), 1 << 30);
    assert_eq!(lcm([u128::MAX / 3, u128::MAX / 5]), u128::MAX / 15 * 15);
}

/// Whether a type has the `ModPow` trait. The inherent method wins where its bound holds.
struct Probe<T>(PhantomData<T>);

impl<T: ModPow> Probe<T> {
    fn has_mod_pow(&self) -> bool {
        true
    }
}

trait Otherwise {
    fn has_mod_pow(&self) -> bool {
        false
    }
}

impl<T> Otherwise for Probe<T> {}

#[test]
fn mod_pow_is_implemented_for_each_width_up_to_64_and_not_for_128() {
    assert!(Probe::<i8>(PhantomData).has_mod_pow());
    assert!(Probe::<i16>(PhantomData).has_mod_pow());
    assert!(Probe::<i32>(PhantomData).has_mod_pow());
    assert!(Probe::<i64>(PhantomData).has_mod_pow());
    assert!(Probe::<isize>(PhantomData).has_mod_pow());
    assert!(Probe::<u8>(PhantomData).has_mod_pow());
    assert!(Probe::<u16>(PhantomData).has_mod_pow());
    assert!(Probe::<u32>(PhantomData).has_mod_pow());
    assert!(Probe::<u64>(PhantomData).has_mod_pow());
    assert!(Probe::<usize>(PhantomData).has_mod_pow());
    assert!(!Probe::<i128>(PhantomData).has_mod_pow());
    assert!(!Probe::<u128>(PhantomData).has_mod_pow());
}

macro_rules! mod_pow_tests {
    ($($modname:ident: $t:ty, $bits:expr, $signed:expr;)*) => { $(
        mod $modname {
            use super::*;

            const BITS: u32 = $bits;

            fn expected(base: $t, exp: $t, m: $t) -> $t {
                let m_wide = m as u128;
                let reduced = (base as i128).rem_euclid(m as i128) as u128;
                reference_pow(reduced, exp as u128, m_wide) as $t
            }

            #[test]
            fn a_modulus_of_one_gives_zero_for_every_input() {
                assert_eq!(mod_pow(7 as $t, 0, 1), 0);
                assert_eq!(mod_pow(7 as $t, 13, 1), 0);
                assert_eq!(mod_pow(<$t>::MAX, <$t>::MAX, 1), 0);
            }

            #[test]
            fn exp_zero_gives_one_mod_the_modulus() {
                assert_eq!(mod_pow(7 as $t, 0, 5), 1);
                assert_eq!(mod_pow(<$t>::MAX, 0, <$t>::MAX), 1);
                assert_eq!(mod_pow(0 as $t, 0, 5), 1);
            }

            #[test]
            fn at_the_limit_of_the_type() {
                let max = <$t>::MAX;
                assert_eq!(mod_pow(max, max, max), 0);
                // max - 1 is -1 mod max, and max is odd.
                assert_eq!(mod_pow(max - 1, 2, max), 1);
                assert_eq!(mod_pow(max - 1, max, max), max - 1);
            }

            #[test]
            fn the_trait_method_is_the_function() {
                assert_eq!(<$t as ModPow>::mod_pow(3, 4, 7), 4);
                assert_eq!(mod_pow(3 as $t, 4, 7), 4);
            }

            #[test]
            fn random_inputs_agree_with_the_reference_and_stay_in_range() {
                let seed = 0xa5a5_5a5a_dead_beefu64.wrapping_mul(BITS as u64);
                let mut rng = Rng(seed);
                for _ in 0..1500 {
                    let base = sample(&mut rng, BITS) as $t;
                    let exp = sample(&mut rng, BITS - $signed as u32) as $t;
                    let m = sample(&mut rng, BITS - $signed as u32) as $t;
                    if m < 1 || (exp as i128) < 0 {
                        continue;
                    }
                    let got = mod_pow(base, exp, m);
                    assert_eq!(got, expected(base, exp, m), "seed {seed:#x}: {base} {exp} {m}");
                    assert!((got as i128) >= 0 && got < m);
                }
            }

            #[test]
            fn a_modulus_below_one_panics_with_the_value() {
                let text = panic_text(|| {
                    let _ = mod_pow(2 as $t, 3, 0);
                });
                assert!(text.contains("modulus must be at least 1") && text.contains("got 0"));
            }

            #[test]
            fn a_negative_exponent_panics_with_the_value() {
                if !$signed {
                    return;
                }
                let exp = (0 as $t).wrapping_sub(1);
                let text = panic_text(|| {
                    let _ = mod_pow(2 as $t, exp, 5);
                });
                assert!(text.contains("exp must not be negative") && text.contains("-1"));
            }

            #[test]
            fn a_negative_modulus_panics_too() {
                if !$signed {
                    return;
                }
                let m = (0 as $t).wrapping_sub(5);
                let text = panic_text(|| {
                    let _ = mod_pow(2 as $t, 3, m);
                });
                assert!(text.contains("modulus must be at least 1") && text.contains("-5"));
            }
        }
    )* };
}

mod_pow_tests! {
    pow_i8: i8, 8, true;
    pow_i16: i16, 16, true;
    pow_i32: i32, 32, true;
    pow_i64: i64, 64, true;
    pow_isize: isize, 64, true;
    pow_u8: u8, 8, false;
    pow_u16: u16, 16, false;
    pow_u32: u32, 32, false;
    pow_u64: u64, 64, false;
    pow_usize: usize, 64, false;
}

#[test]
fn mod_pow_over_every_8_bit_base_and_modulus_matches_the_reference() {
    for m in 1..=i8::MAX {
        for base in i8::MIN..=i8::MAX {
            for exp in [0, 1, 2, 3, 4, 5, 7, 11, 13, 100, 126, 127] {
                let reduced = (base as i32).rem_euclid(m as i32) as u128;
                let expected = reference_pow(reduced, exp as u128, m as u128) as i8;
                assert_eq!(mod_pow(base, exp, m), expected, "{base} {exp} {m}");
            }
        }
    }
    for m in 1..=u8::MAX {
        for base in 0..=u8::MAX {
            for exp in [0, 1, 2, 3, 5, 8, 13, 100, 254, 255] {
                let expected = reference_pow((base % m) as u128, exp as u128, m as u128) as u8;
                assert_eq!(mod_pow(base, exp, m), expected, "{base} {exp} {m}");
            }
        }
    }
}

#[test]
fn a_negative_base_is_reduced_first() {
    assert_eq!(mod_pow(-2i32, 3, 5), 2);
    assert_eq!(mod_pow(-1i64, 3, 7), 6);
    assert_eq!(mod_pow(-7i8, 1, 7), 0);
    assert_eq!(mod_pow(i8::MIN, 1, i8::MAX), 126);
    assert_eq!(mod_pow(i16::MIN, 1, i16::MAX), i16::MAX - 1);
    assert_eq!(mod_pow(i32::MIN, 1, i32::MAX), i32::MAX - 1);
    assert_eq!(mod_pow(i64::MIN, 1, i64::MAX), i64::MAX - 1);
    assert_eq!(mod_pow(isize::MIN, 1, isize::MAX), isize::MAX - 1);
}

#[test]
fn near_the_top_of_the_64_bit_range() {
    // 2^64 is 1 mod 2^64 - 1, 2^32 is 1 mod 2^32 - 1.
    assert_eq!(mod_pow(2u64, 64, u64::MAX), 1);
    assert_eq!(mod_pow(2u32, 32, u32::MAX), 1);
    // The doc's own examples.
    assert_eq!(mod_pow(3i64, 200, 1_000_000_007), 136_318_165);
    assert_eq!(mod_pow(5u64, 3, u64::MAX), 125);
    // 2^64 - 59 is the largest 64-bit prime: Fermat, with a modulus whose square needs u128.
    let p = u64::MAX - 58;
    assert_eq!(mod_pow(2u64, p - 1, p), 1);
    assert_eq!(mod_pow(123_456_789u64, p - 1, p), 1);
    assert_eq!(mod_pow(p - 1, p - 1, p), 1);
    // A base at the top against a smaller modulus.
    assert_eq!(mod_pow(u64::MAX, 1, 3), 0);
    let reduced = u64::MAX % 1_000_000_007;
    assert_eq!(
        mod_pow(u64::MAX, u64::MAX, 1_000_000_007) as u128,
        reference_pow(reduced as u128, u64::MAX as u128, 1_000_000_007)
    );
}

#[test]
fn an_enormous_exponent_is_no_more_work_than_its_bits() {
    // A loop over the exponent would not end; square and multiply takes 64 rounds.
    assert_eq!(
        mod_pow(3u64, u64::MAX, 1_000_000_007) as u128,
        reference_pow(3, u64::MAX as u128, 1_000_000_007)
    );
    assert_eq!(mod_pow(2i64, i64::MAX, 3), 2);
}
