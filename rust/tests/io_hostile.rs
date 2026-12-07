//! Input built to hurt: very long tokens and lines, invalid UTF-8, NUL bytes, and counts no
//! input could back. Every run must end in a clean panic or a right answer, never a signal,
//! a hang or a wrong value.

mod support;

use support::run;

const MEGABYTES: usize = 1 << 22;

#[test]
fn a_very_long_token_is_read_whole() {
    let token = "z".repeat(MEGABYTES);
    let input = format!("  {token}  tail\n");
    let got = run("read:String", input.as_bytes());
    got.assert_ok(&format!("\"{token}\"\n"));
}

#[test]
fn a_very_long_number_is_named_when_it_cannot_parse() {
    let digits = "9".repeat(MEGABYTES);
    run("read:i64", digits.as_bytes()).assert_panic(&format!("cannot parse \"{}", &digits[..64]));
}

#[test]
fn a_very_long_number_with_leading_zeros_fits() {
    let token = format!("{}42", "0".repeat(MEGABYTES));
    run("read:i64", token.as_bytes()).assert_ok("42\n");
}

#[test]
fn a_very_long_line_is_read_whole() {
    let tokens = 400_000;
    let input = "ab ".repeat(tokens) + "\nnext";
    let got = run("read_ln_strings", input.as_bytes());
    assert_eq!(got.code, Some(0), "stderr: {}", got.stderr);
    assert_eq!(got.out().matches("\"ab\"").count(), tokens);
}

#[test]
fn many_short_tokens_are_read() {
    let n = 200_000;
    let input = "7 ".repeat(n);
    run(&format!("read_n_bytes:{n}"), input.as_bytes()).assert_ok(&format!("{n}\n"));
}

#[test]
fn invalid_utf8_in_a_token_panics_and_does_not_end_in_a_signal() {
    for bytes in [
        b"\xff".as_slice(),
        b"12\xff".as_slice(),
        b"\xc3\x28".as_slice(),
        b"\xed\xa0\x80".as_slice(),
    ] {
        for scenario in ["read:String", "read:i32", "skip_alone", "read_n:1"] {
            let got = run(scenario, bytes);
            assert_eq!(
                got.code,
                Some(101),
                "{scenario} on {bytes:?}: {}",
                got.stderr
            );
        }
    }
}

#[test]
fn invalid_utf8_in_a_token_is_named_in_morfos_own_message() {
    run("read:String", b"a\xa0b rest").assert_panic("morfo: cannot read \"a\u{fffd}b\"");
    run("read:i32", b"1\xff\n").assert_panic("the token is not UTF-8");
    run("skip_alone", b"\xff\n").assert_panic("morfo: cannot read");
}

#[test]
fn invalid_utf8_after_a_good_token_is_not_reached_until_asked_for() {
    run("read_iter_first:9", b"5 \xff").assert_ok("Some(5)\n");
    let got = run("read_iter_all", b"1 \xff 3");
    assert_eq!(got.code, Some(101), "stderr: {}", got.stderr);
}

#[test]
fn invalid_utf8_in_a_line_panics_and_does_not_end_in_a_signal() {
    for scenario in [
        "read_ln_vec",
        "read_ln_strings",
        "read_ln_iter_sum",
        "skip_ln_alone",
    ] {
        for bytes in [b"\xff\n".as_slice(), b"1 2 \xc3\n".as_slice()] {
            run(scenario, bytes).assert_panic("morfo: failed to read from stdin");
        }
    }
}

#[test]
fn nul_bytes_are_ordinary_characters_of_a_token() {
    run("read:String", b"a\0b rest").assert_ok("\"a\\0b\"\n");
    run("read_ln_strings", b"a\0 b\0\0\n").assert_ok("[\"a\\0\", \"b\\0\\0\"]\n");
    run("read:i32", b"1\0").assert_panic("morfo: cannot parse \"1\\0\" as i32");
    run("read_ln_vec", b"1 \x002\n").assert_panic("morfo: cannot parse \"\\02\" as i32");
}

#[test]
fn a_count_no_input_can_back_panics_instead_of_reading_forever() {
    // The panic is not always "end of input" (see the findings on enormous counts); what the
    // error contract asks is that it be a panic, and that it end.
    let max = usize::MAX;
    for scenario in [
        format!("read_n:{max}"),
        format!("read_n_strings:{max}"),
        format!("read_n_set:{max}"),
    ] {
        let got = run(&scenario, b"1 2 3\n");
        assert_eq!(got.code, Some(101), "{scenario}: {}", got.stderr);
    }
    run(&format!("skip_n:{max}"), b"1 2 3\n").assert_panic("end of input");
}

#[test]
fn an_enormous_count_stays_lazy_in_read_iter() {
    run(&format!("read_iter_first:{}", usize::MAX), b"5 6\n").assert_ok("Some(5)\n");
}

#[test]
fn a_count_of_zero_needs_no_input_at_all() {
    run("read_n:0", b"").assert_ok("[]\n");
    run("read_iter_first:0", b"").assert_ok("None\n");
}
