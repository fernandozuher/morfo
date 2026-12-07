//! The grammar of a numeric token, written from docs/modules/io-input.md: one grammar in every
//! port whose reader names the type. `from_str` already follows it, bar one case: it answers
//! infinity for a decimal number past the largest value, where an integer past its own range
//! is an error.

mod support;

use support::run;

fn reads(ty: &str, token: &str, expected: &str) {
    run(&format!("read:{ty}"), format!("{token}\n").as_bytes()).assert_ok(&format!("{expected}\n"));
}

fn refuses(ty: &str, token: &str) {
    let needle = format!("morfo: cannot parse {token:?} as {ty}");
    run(&format!("read:{ty}"), format!("{token}\n").as_bytes()).assert_panic(&needle);
}

#[test]
fn an_integer_is_a_sign_and_ascii_decimal_digits() {
    for ty in ["i8", "i32", "i64", "u8", "u64"] {
        for (token, value) in [("+5", "5"), ("010", "10"), ("08", "8"), ("0", "0")] {
            reads(ty, token, value);
        }
        for token in [
            "0x10", "0b11", "0o17", "1_000", "1e3", "5.0", "12abc", "+", "-", "++5", "5-", "٣",
            "１２",
        ] {
            refuses(ty, token);
        }
    }
    reads("i32", "-0", "0");
    reads("i64", "-7", "-7");
}

#[test]
fn an_unsigned_type_takes_no_minus() {
    for ty in ["u8", "u32", "u64", "usize"] {
        refuses(ty, "-0");
        refuses(ty, "-1");
        reads(ty, "+0", "0");
    }
}

#[test]
fn a_floating_point_token_is_decimal() {
    for ty in ["f64", "f32"] {
        for (token, value) in [
            ("1.5", "1.5"),
            ("-2", "-2.0"),
            ("+3", "3.0"),
            (".5", "0.5"),
            ("5.", "5.0"),
            ("1e3", "1000.0"),
            ("1E-2", "0.01"),
            ("+1.5e+2", "150.0"),
            ("010", "10.0"),
            ("-0", "-0.0"),
        ] {
            reads(ty, token, value);
        }
        for token in [
            "0x10", "0x1p3", "1p3", "1d", "1.5f", "1e", "1e+", ".", "e5", "+", "1_0", "1,5", "++1",
            "1.5.2", "٣.5",
        ] {
            refuses(ty, token);
        }
    }
}

#[test]
fn inf_infinity_and_nan_in_any_case_with_a_sign() {
    for ty in ["f64", "f32"] {
        for token in ["inf", "+INF", "Infinity", "+infinity", "iNfInItY"] {
            reads(ty, token, "inf");
        }
        for token in ["-inf", "-INFINITY"] {
            reads(ty, token, "-inf");
        }
        for token in ["nan", "NaN", "-nan", "+NAN"] {
            reads(ty, token, "NaN");
        }
        for token in [
            "infinit",
            "in",
            "nan(abc)",
            "nan()",
            "nanx",
            "infinityy",
            "+-inf",
        ] {
            refuses(ty, token);
        }
    }
}

#[test]
fn a_number_past_the_largest_is_refused() {
    for token in ["1e400", "-1e400", "1.7976931348623159e308"] {
        refuses("f64", token);
    }
    for token in ["1e39", "-1e39", "3.4028236e38", "1e400"] {
        refuses("f32", token);
    }
    // 309 digits and no exponent.
    let digits = "9".repeat(309);
    refuses("f64", &digits);
    refuses("f32", &"9".repeat(39));

    // The largest of each, and what rounds down to it, are read.
    reads("f64", "1.7976931348623157e308", "1.7976931348623157e308");
    reads("f64", "1.7976931348623158e308", "1.7976931348623157e308");
    reads("f32", "3.4028235e38", "3.4028235e38");
    reads(
        "f32",
        "340282346638528859811704183484516925440",
        "3.4028235e38",
    );

    // The message says which of the two it was.
    run("read:f64", b"1e400\n").assert_panic("morfo: cannot parse \"1e400\" as f64: out of range");
}

#[test]
fn a_number_under_the_smallest_is_a_subnormal_or_a_zero() {
    reads("f64", "1e-400", "0.0");
    reads("f64", "-1e-400", "-0.0");
    reads("f64", "5e-324", "5e-324");
    reads("f64", "2.2250738585072011e-308", "2.225073858507201e-308");
    reads("f32", "1e-50", "0.0");
    reads("f32", "1e-45", "1e-45");
}

#[test]
fn every_reader_refuses_a_number_past_the_largest() {
    let needle = "morfo: cannot parse \"1e400\" as f64: out of range";
    run("read_ln_iter_values", b"1 1e400 2\n").assert_panic(needle);
    run("many3", b"1 1e400 x\n").assert_panic(needle);
}
