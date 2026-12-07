//! Every reading and writing function through a real process, text on a pipe. The expected
//! answers are written from docs/modules/io-input.md and io-output.md.

mod support;

use support::run;

fn read_ok(scenario: &str, input: &str, expected: &str) {
    run(scenario, input.as_bytes()).assert_ok(expected);
}

#[test]
fn read_each_integer_width_at_its_limits() {
    let widths: [(&str, &str, &str); 12] = [
        ("i8", "-128", "127"),
        ("i16", "-32768", "32767"),
        ("i32", "-2147483648", "2147483647"),
        ("i64", "-9223372036854775808", "9223372036854775807"),
        (
            "i128",
            "-170141183460469231731687303715884105728",
            "170141183460469231731687303715884105727",
        ),
        ("isize", "-9223372036854775808", "9223372036854775807"),
        ("u8", "0", "255"),
        ("u16", "0", "65535"),
        ("u32", "0", "4294967295"),
        ("u64", "0", "18446744073709551615"),
        ("u128", "0", "340282366920938463463374607431768211455"),
        ("usize", "0", "18446744073709551615"),
    ];
    for (ty, lo, hi) in widths {
        let scenario = format!("read:{ty}");
        for value in [lo, hi] {
            read_ok(&scenario, &format!("  {value}\n"), &format!("{value}\n"));
        }
    }
}

#[test]
fn read_one_past_each_integer_limit_panics_naming_the_token() {
    let past: [(&str, &str); 12] = [
        ("i8", "128"),
        ("i16", "-32769"),
        ("i32", "2147483648"),
        ("i64", "-9223372036854775809"),
        ("i128", "170141183460469231731687303715884105728"),
        ("isize", "9223372036854775808"),
        ("u8", "256"),
        ("u16", "65536"),
        ("u32", "-1"),
        ("u64", "18446744073709551616"),
        ("u128", "340282366920938463463374607431768211456"),
        ("usize", "-1"),
    ];
    for (ty, token) in past {
        let needle = format!("morfo: cannot parse \"{token}\" as {ty}");
        run(&format!("read:{ty}"), format!("{token}\n").as_bytes()).assert_panic(&needle);
    }
}

#[test]
fn read_the_other_scalar_types() {
    read_ok("read:f64", "2.5\n", "2.5\n");
    read_ok("read:f32", "-0.5\n", "-0.5\n");
    read_ok("read:f64", "1e3\n", "1000.0\n");
    read_ok("read:f64", "inf\n", "inf\n");
    read_ok("read:bool", "true\n", "true\n");
    read_ok("read:char", "é\n", "'é'\n");
    read_ok("read:String", "héllo world\n", "\"héllo\"\n");
    // The doc's "panic, naming the token".
    run("read:bool", b"yes\n").assert_panic("morfo: cannot parse \"yes\" as bool");
    run("read:char", b"ab\n").assert_panic("morfo: cannot parse \"ab\" as char");
    run("read:f64", b"1.5.2\n").assert_panic("morfo: cannot parse \"1.5.2\" as f64");
}

#[test]
fn a_token_is_read_past_any_whitespace_and_across_lines() {
    read_ok("many3", "\n\t 1\r\n\n 2.5\t\tx\n", "(1, 2.5, 'x')\n");
}

#[test]
fn read_past_the_end_panics() {
    for scenario in ["read:i32", "read:String", "read:char"] {
        run(scenario, b"").assert_panic("end of input");
        run(scenario, b" \n\t\r\n").assert_panic("end of input");
    }
}

#[test]
fn read_many_of_every_arity() {
    read_ok("many2", "7 seven\n", "(7, \"seven\")\n");
    read_ok("many3", "7 2.5 x\n", "(7, 2.5, 'x')\n");
    read_ok("many4", "255 -32768 7 -1\n", "(255, -32768, 7, -1)\n");
    read_ok("many5", "s false -1 2 -3\n", "(\"s\", false, -1, 2, -3)\n");
    read_ok("many6", "1 2 3 4 5 6\n", "(1, 2, 3, 4, 5, 6)\n");
    read_ok(
        "many7",
        "a b c 0.5 1.5 -1 1\n",
        "('a', 'b', 'c', 0.5, 1.5, -1, 1)\n",
    );
    read_ok(
        "many8",
        "-1 1 -2 2 -3 3 -4 4\n",
        "(-1, 1, -2, 2, -3, 3, -4, 4)\n",
    );
}

#[test]
fn read_many_reads_left_to_right_and_across_lines() {
    read_ok("many6", "1\n2 3\n\n4\n5 6", "(1, 2, 3, 4, 5, 6)\n");
}

#[test]
fn read_many_fails_on_the_bad_element_and_at_the_end() {
    run("many8", b"-1 1 -2 2 x 3 -4 4\n").assert_panic("morfo: cannot parse \"x\" as i32");
    run("many8", b"-1 1 -2\n").assert_panic("end of input");
}

#[test]
fn read_n_into_each_container() {
    read_ok("read_n:3", "1 2\n3\n", "[1, 2, 3]\n");
    read_ok("read_n_deque", "1 2 3\n", "[1, 2, 3]\n");
    read_ok("read_n_btree", "3 1 3 2\n", "{1, 2, 3}\n");
    read_ok("read_n_hash", "3 1 3 2\n", "{1, 2, 3}\n");
    read_ok("read_n_string", "a b c\n", "\"abc\"\n");
}

#[test]
fn read_n_of_zero_reads_nothing() {
    read_ok("read_n_then_read", "42\n", "[]\n42\n");
}

#[test]
fn read_n_past_the_end_panics() {
    run("read_n:4", b"1 2 3\n").assert_panic("end of input");
    run("read_n:1", b"x\n").assert_panic("morfo: cannot parse \"x\" as i32");
}

#[test]
fn read_iter_yields_n_values() {
    read_ok("read_iter_all", "1\n2 3\n", "[1, 2, 3]\n");
}

#[test]
fn read_iter_reads_nothing_until_asked() {
    // Each token goes to whichever call asks next, and the first to the plain read: the
    // iterator read nothing when it was created.
    read_ok(
        "read_iter_interleaved",
        "1 2 3 4 5\n",
        "1\nSome(2)\n3\nSome(4)\nSome(5)\nNone\n",
    );
    read_ok("read_iter_never_consumed", "first second\n", "\"first\"\n");
    read_ok("read_iter_zero", "9\n", "0\n9\n");
}

#[test]
fn read_iter_stopped_early_leaves_the_rest_on_the_stream() {
    read_ok("read_iter_stop_early", "1 2 rest\n", "[1, 2]\n\"rest\"\n");
    // A bad token after the point where the caller stopped is never reached.
    read_ok("read_iter_first:3", "5 x\n", "Some(5)\n");
}

#[test]
fn read_iter_fails_when_it_reaches_the_problem() {
    run("read_iter_all", b"1 2\n").assert_panic("end of input");
    run("read_iter_all", b"1 two 3\n").assert_panic("morfo: cannot parse \"two\" as i32");
}

#[test]
fn read_ln_into_each_container() {
    read_ok("read_ln_vec", "1 2 3\nnext\n", "[1, 2, 3]\n");
    read_ok("read_ln_deque", "4 5\n", "[4, 5]\n");
    read_ok("read_ln_btree", "3 1 3\n", "{1, 3}\n");
    read_ok("read_ln_strings", "é  b\tc\n", "[\"é\", \"b\", \"c\"]\n");
    read_ok("read_ln_chars", "a é\n", "\"aé\"\n");
    read_ok("read_ln_vec", "  1\t2\r\n", "[1, 2]\n");
    read_ok("read_ln_vec", "1 2", "[1, 2]\n");
}

#[test]
fn read_ln_reads_one_line_and_leaves_the_next() {
    read_ok("read_ln_then_read", "1 2\n3 4\n", "[1, 2]\n3\n");
}

#[test]
fn read_ln_passes_over_blank_lines() {
    // io-input.md, "Blank lines are skipped".
    read_ok("read_ln_vec", "\n  \n\t\n1 2\n", "[1, 2]\n");
}

#[test]
fn read_ln_fails_on_the_bad_token_and_at_the_end() {
    run("read_ln_vec", b"1 x 3\n").assert_panic("morfo: cannot parse \"x\" as i32");
    run("read_ln_vec", b"").assert_panic("end of input");
    run("read_ln_vec", b"\n \n").assert_panic("end of input");
}

#[test]
fn read_ln_iter_yields_the_line() {
    read_ok("read_ln_iter_sum", "1 2 3\n", "6\n");
    read_ok("read_ln_iter_values", "0.5 -1.5\n", "[0.5, -1.5]\n");
    read_ok("read_ln_iter_two_lines", "1 2\n\n3\n", "[1, 2]\n[3]\n");
}

#[test]
fn read_ln_iter_fails_on_the_bad_token_and_at_the_end() {
    run("read_ln_iter_sum", b"1 x\n").assert_panic("morfo: cannot parse \"x\" as i32");
    run("read_ln_iter_sum", b"").assert_panic("end of input");
}

#[test]
fn skip_input_discards_one_token() {
    read_ok("skip", "drop keep\n", "\"keep\"\n");
    read_ok("skip", "\n\ndrop\n keep\n", "\"keep\"\n");
    run("skip_alone", b"").assert_panic("end of input");
}

#[test]
fn skip_input_n_discards_n_tokens() {
    read_ok("skip_n:0", "keep\n", "\"keep\"\n");
    read_ok("skip_n:2", "a b\nkeep\n", "\"keep\"\n");
    run("skip_n:3", b"a b\n").assert_panic("end of input");
}

#[test]
fn skip_input_ln_discards_one_line() {
    read_ok("skip_ln", "drop this\nkeep\n", "\"keep\"\n");
    // A blank line is not a line: it is passed over and the next non-blank one is skipped.
    read_ok("skip_ln", "\n\ndrop\nkeep\n", "\"keep\"\n");
    run("skip_ln_alone", b"").assert_panic("end of input");
    run("skip_ln_alone", b"\n\n").assert_panic("end of input");
}

#[test]
fn print_joins_with_a_space_and_ends_the_line() {
    read_ok("print_ints", "", "1 -2 3\n");
    read_ok("print_one", "", "only\n");
    read_ok("print_strings", "", "a b c\n");
    read_ok("print_chars", "", "x é\n");
    read_ok("print_display", "", "(1,2) (-3,4)\n");
    read_ok("print_empty", "", "\n");
}

#[test]
fn print_of_floats_is_display() {
    // Display, not Debug: no exponent, and no `.0` forced onto a whole number.
    read_ok("print_floats", "", "1.5 -0.25 1000000000000000000000\n");
}

#[test]
fn print_sep_takes_any_separator() {
    read_ok("print_sep_ints", "", "1, 2, 3\n");
    read_ok("print_sep_empty_sep", "", "123\n");
    read_ok("print_sep_newline", "", "a\nb\n");
    read_ok("print_sep_unicode", "", "1→é2\n");
    read_ok("print_sep_one", "", "9\n");
    read_ok("print_sep_empty_values", "", "\n");
}

#[test]
fn println_puts_each_element_on_its_own_line() {
    read_ok("println_slice", "", "1\n2\n3\n");
    read_ok("println_vec", "", "a\nb\n");
    read_ok("println_range", "", "4\n5\n6\n");
    read_ok("println_adaptor", "", "10\n20\n");
    read_ok("println_map_values", "", "one\ntwo\n");
    read_ok("println_floats", "", "0.5\n-1.25\n");
    read_ok("println_display", "", "(0,0)\n");
    read_ok("println_empty", "", "");
}

#[test]
fn println_may_drain_a_lazy_read_while_it_holds_stdout() {
    read_ok("println_echoes_input", "1 2 3\n", "1\n2\n3\n");
}

#[test]
fn output_lands_in_the_order_it_was_written() {
    // io-output.md: nothing stays buffered past the call to land out of order with the
    // caller's own printing.
    read_ok("output_order", "", "a1\n2\nb3\nc\n4-5\n6\n");
}

#[test]
fn reading_and_printing_compose() {
    read_ok("print_after_read", "3\n7 8 9\n", "7 8 9\n9\n8\n7\n");
}

#[test]
fn println_flushes_what_it_had_when_its_iterator_panics() {
    let run = run("println_panicking_iterator", b"");
    run.assert_panic("the iterator gave up");
    assert_eq!(run.out(), "0\n1\n");
}

#[test]
fn println_holds_a_bounded_amount_while_a_long_sequence_prints() {
    // io-output.md: "O(1) extra memory, not O(total output): the buffer is flushed on
    // reaching 64 KB". Two million bytes of output, in a process that allocates next to
    // nothing else.
    let run = run("println_lazy:1000000", b"");
    assert_eq!(run.code, Some(0));
    assert_eq!(run.stdout.len(), 2_000_000);
    let peak: u64 = run
        .stderr
        .trim()
        .strip_prefix("peak ")
        .expect("the probe reports its peak")
        .parse()
        .expect("a number");
    assert!(peak < 200_000, "peak of {peak} bytes for 2 MB of output");
}

/// How many times the probe's scenario allocated, with what it printed.
fn allocations(scenario: &str, input: &[u8]) -> (u64, String) {
    let run = run(scenario, input);
    assert_eq!(run.code, Some(0), "stderr: {}", run.stderr);
    let made = run
        .stderr
        .trim()
        .strip_prefix("allocations ")
        .expect("the probe reports its allocations")
        .parse()
        .expect("a number");
    (made, run.out())
}

#[test]
fn reading_a_number_allocates_nothing_per_token() {
    // The token is parsed where it was collected: a number needs no String of its own. What
    // is left is the result, the buffer over stdin and the one the token is collected in.
    let n = 20_000;
    let sum = (n * (n - 1) / 2).to_string();
    for separator in [" ", "\n", " \t\r\n"] {
        let mut input = (0..n)
            .map(|i| i.to_string())
            .collect::<Vec<_>>()
            .join(separator);
        input.push('\n');
        let (made, out) = allocations(&format!("allocations_read:{n}"), input.as_bytes());
        assert_eq!(out, format!("{sum}\n"));
        assert!(made <= 8, "read made {made} allocations for {n} tokens");
        let (made, out) = allocations(&format!("allocations_read_n:{n}"), input.as_bytes());
        assert_eq!(out, format!("{sum}\n"));
        assert!(made <= 8, "read_n made {made} allocations for {n} tokens");
        let (made, out) = allocations(&format!("allocations_read_iter:{n}"), input.as_bytes());
        assert_eq!(out, format!("{sum}.0\n"));
        assert!(
            made <= 8,
            "read_iter made {made} allocations for {n} tokens"
        );
    }
}

#[test]
fn skipping_a_token_allocates_nothing_per_token() {
    let n = 20_000;
    let mut input = "word ".repeat(n);
    input.push_str("last\n");
    let (made, out) = allocations(&format!("allocations_skip_n:{n}"), input.as_bytes());
    assert_eq!(out, "\"last\"\n");
    // The String the probe reads afterwards is one of them.
    assert!(
        made <= 8,
        "skip_input_n made {made} allocations for {n} tokens"
    );
}

#[test]
fn a_token_longer_than_the_buffer_over_stdin_is_one_token() {
    // The buffer is refilled in the middle of it, more than once.
    let long = "7".repeat(300_000);
    let input = format!("  {long} x{long}y\n");
    run("read_n_strings:2", input.as_bytes()).assert_ok("2\n");
    run("skip", input.as_bytes()).assert_ok(&format!("{:?}\n", format!("x{long}y")));
}

#[test]
fn a_write_to_a_closed_pipe_is_reported() {
    // println.rs: "Explicit, because BufWriter's own Drop discards the error."
    support::run_into_broken_pipe("println_broken_pipe")
        .assert_panic("morfo: failed to write to stdout");
    // print goes through std::println!, which panics on the same failure.
    let printed = support::run_into_broken_pipe("print_broken_pipe");
    assert_eq!(printed.code, Some(101), "stderr: {}", printed.stderr);
}
