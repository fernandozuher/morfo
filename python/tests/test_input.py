"""read, readln, skip_input and skip_input_ln through a real process.

tests/shared/io_fixtures.py holds what every port shares; here is what is
Python's own: the cast, the `n` and `container` arguments, the lazy `map`, the
kind of each error, and the keyword forms. docs/modules/io-input.md.
"""

import os
import select
import subprocess
import sys
import unittest

from proc import HEADER, TIMEOUT_SECONDS, environment, output, raises


class ReadScalar(unittest.TestCase):
    def test_the_cast_decides_the_type(self):
        self.assertEqual(output("print(repr(read(int)))", b"42\n"), ["42"])
        self.assertEqual(output("print(repr(read(float)))", b"2.5\n"), ["2.5"])
        self.assertEqual(output("print(repr(read(str)))", b"abc\n"), ["'abc'"])

    def test_any_callable_is_a_cast(self):
        program = """
from decimal import Decimal
from fractions import Fraction
print(repr(read(Decimal)))
print(repr(read(Fraction)))
print(repr(read(str.upper)))
print(repr(read(lambda s: s[::-1])))
print(repr(read(bytes.fromhex)))
"""
        self.assertEqual(
            output(program, b"1.50 3/4 abc xyz 4142\n"),
            ["Decimal('1.50')", "Fraction(3, 4)", "'ABC'", "'zyx'", "b'AB'"],
        )

    def test_one_token_is_taken_and_the_line_stays(self):
        program = "print(repr(read(str)), repr(read(int)), repr(readln(str, list)))"
        self.assertEqual(output(program, b"a 7 b c\n"), ["'a' 7 ['b', 'c']"])

    def test_the_cast_gets_the_token_alone_and_once(self):
        program = """
seen = []
def cast(s):
    seen.append(s)
    return len(s)
print(read(cast), seen)
"""
        self.assertEqual(output(program, b"  \n\t word next\n"), ["4 ['word']"])

    def test_explicit_none_is_the_scalar_form(self):
        self.assertEqual(output("print(repr(read(int, None)))", b"5\n"), ["5"])

    def test_read_with_no_cast_is_an_error(self):
        # "No port lets the caller omit the type or parser."
        self.assertEqual(raises("read()", b"5\n"), "TypeError")


class ReadMany(unittest.TestCase):
    def test_a_list_of_n_cast_values(self):
        self.assertEqual(output("print(repr(read(int, 3)))", b"1 2 3 4\n"), ["[1, 2, 3]"])
        self.assertEqual(output("print(repr(read(float, 2)))", b"1 2.5\n"), ["[1.0, 2.5]"])
        self.assertEqual(output("print(repr(read(str, 2)))", b"a b\n"), ["['a', 'b']"])

    def test_n_may_be_a_keyword(self):
        self.assertEqual(output("print(repr(read(int, n=2)))", b"1 2\n"), ["[1, 2]"])

    def test_the_tokens_may_span_lines(self):
        self.assertEqual(output("print(repr(read(int, 4)))", b"1\n\n2 3\n  4\n"), ["[1, 2, 3, 4]"])

    def test_one_is_a_list_of_one_not_a_scalar(self):
        self.assertEqual(output("print(repr(read(int, 1)))", b"9\n"), ["[9]"])

    def test_zero_is_empty_and_takes_nothing(self):
        self.assertEqual(output("print(repr(read(int, 0)), read(int))", b"7\n"), ["[] 7"])

    def test_zero_needs_no_input(self):
        self.assertEqual(output("print(repr(read(int, 0)))", b""), ["[]"])

    def test_destructuring_stands_in_for_several_scalars(self):
        # The row "several scalars, one call": Python omits the form because of this.
        self.assertEqual(output("a, b = read(int, 2); print(a + b)", b"3 4\n"), ["7"])

    def test_a_set_is_the_callers_wrapping(self):
        program = "print(sorted(set(read(str, 3))))"
        self.assertEqual(output(program, b"b a b\n"), ["['a', 'b']"])


class ReadFailures(unittest.TestCase):
    def test_end_of_input_is_eoferror(self):
        self.assertEqual(raises("read(int)", b""), "EOFError")
        self.assertEqual(raises("read(str)", b"  \n\n"), "EOFError")

    def test_a_string_read_at_the_end_is_not_an_empty_token(self):
        self.assertEqual(raises("read(str)", b"\n"), "EOFError")

    def test_end_of_input_in_the_middle_of_n(self):
        self.assertEqual(raises("read(int, 3)", b"1 2\n"), "EOFError")

    def test_a_token_that_does_not_parse_raises_what_the_cast_raises(self):
        self.assertEqual(raises("read(int)", b"abc\n"), "ValueError")
        self.assertEqual(raises("read(float)", b"abc\n"), "ValueError")
        self.assertEqual(raises("read(int, 2)", b"1 x\n"), "ValueError")

    def test_after_a_refused_token_the_next_read_takes_the_one_after_it(self):
        program = """
try:
    read(int, 4)
except ValueError:
    print("bad")
print(read(int), read(int))
"""
        self.assertEqual(output(program, b"1 x 3 4\n"), ["bad", "3 4"])
        self.assertEqual(output(program, b"1\nx\n3\n4\n"), ["bad", "3 4"])
        self.assertEqual(output(program, b"1 2\nx 3\n4\n"), ["bad", "3 4"])

    def test_a_casts_own_error_is_not_translated(self):
        program = "read({'a': 1}.__getitem__)"
        self.assertEqual(raises(program, b"b\n"), "KeyError")

        program = "readln({'a': 1}.__getitem__, list)"
        self.assertEqual(raises(program, b"b\n"), "KeyError")


class ReadlnLazy(unittest.TestCase):
    def test_no_container_is_a_map(self):
        program = "it = readln(int); print(type(it) is map); print(list(it))"
        self.assertEqual(output(program, b"1 2 3\n"), ["True", "[1, 2, 3]"])

    def test_explicit_none_is_a_map_too(self):
        program = "it = readln(int, None); print(type(it) is map); print(list(it))"
        self.assertEqual(output(program, b"1 2\n"), ["True", "[1, 2]"])

    def test_the_cast_runs_only_when_iterated(self):
        program = """
seen = []
def cast(s):
    seen.append(s)
    return int(s)
it = readln(cast)
print(seen)
print(next(it), seen)
print(next(it), seen)
"""
        self.assertEqual(
            output(program, b"1 2 3\n"),
            ["[]", "1 ['1']", "2 ['1', '2']"],
        )

    def test_a_bad_token_fails_when_reached_not_at_the_call(self):
        program = """
it = readln(int)
print("called")
print(next(it))
try:
    next(it)
except ValueError:
    print("bad")
print(next(it))
"""
        self.assertEqual(output(program, b"1 x 3\n"), ["called", "1", "bad", "3"])

    def test_the_line_is_taken_at_the_call_not_at_the_iteration(self):
        program = """
it = readln(int)
print(read(int))
print(list(it))
print(read(int))
"""
        self.assertEqual(output(program, b"1 2\n3 4\n"), ["3", "[1, 2]", "4"])

    def test_it_is_an_iterator_good_for_one_pass(self):
        program = """
it = readln(int)
print(iter(it) is it)
print(list(it), list(it))
"""
        self.assertEqual(output(program, b"1 2\n"), ["True", "[1, 2] []"])

    def test_end_of_input_is_raised_at_the_call(self):
        self.assertEqual(raises("readln(int)", b""), "EOFError")

    def test_a_map_of_a_line_of_blanks_is_the_next_line(self):
        program = "print(list(readln(int)))"
        self.assertEqual(output(program, b"\n \t \n1 2\n"), ["[1, 2]"])


class ReadlnContainers(unittest.TestCase):
    def test_each_supported_container(self):
        cases = [
            ("list", "[1, 2, 1]"),
            ("tuple", "(1, 2, 1)"),
            ("sorted_set", "[1, 2]"),
            ("sorted_frozenset", "[1, 2]"),
        ]
        programs = {
            "list": "print(repr(readln(int, list)))",
            "tuple": "print(repr(readln(int, tuple)))",
            "sorted_set": "r = readln(int, set); assert type(r) is set; print(sorted(r))",
            "sorted_frozenset": "r = readln(int, frozenset); assert type(r) is frozenset; print(sorted(r))",
        }
        for name, expected in cases:
            with self.subTest(name):
                self.assertEqual(output(programs[name], b"1 2 1\n"), [expected])

    def test_exact_types(self):
        program = """
print(type(readln(int, list)).__name__)
print(type(readln(int, tuple)).__name__)
"""
        self.assertEqual(output(program, b"1\n2\n"), ["list", "tuple"])

    def test_container_may_be_a_keyword(self):
        self.assertEqual(output("print(repr(readln(int, container=list)))", b"1 2\n"), ["[1, 2]"])

    def test_the_cast_applies_to_each_token(self):
        self.assertEqual(output("print(repr(readln(float, list)))", b"1 2.5\n"), ["[1.0, 2.5]"])
        self.assertEqual(output("print(repr(readln(str, tuple)))", b"a bc\n"), ["('a', 'bc')"])

    def test_words_deduplicated_by_set(self):
        self.assertEqual(output("print(sorted(readln(str, set)))", b"b a b\n"), ["['a', 'b']"])

    def test_a_bad_token_fails_at_the_call(self):
        self.assertEqual(raises("readln(int, list)", b"1 x\n"), "ValueError")

    def test_end_of_input_is_eoferror(self):
        for container in ("list", "tuple", "set", "frozenset"):
            with self.subTest(container):
                self.assertEqual(raises(f"readln(int, {container})", b"\n \n"), "EOFError")

    def test_anything_else_as_container_is_typeerror(self):
        for container in ("dict", "str", "bytes", "[]", "__import__('collections').deque",
                          "type('L', (list,), {})", "1"):
            with self.subTest(container):
                self.assertEqual(raises(f"readln(int, {container})", b"1 2\n"), "TypeError")

    def test_only_one_line_is_collected(self):
        program = "print(repr(readln(int, list))); print(repr(readln(int, list)))"
        self.assertEqual(output(program, b"1 2\n3\n"), ["[1, 2]", "[3]"])


class Skip(unittest.TestCase):
    def test_default_is_one_token(self):
        self.assertEqual(output("skip_input(); print(read(int))", b"1 2\n"), ["2"])

    def test_a_count(self):
        self.assertEqual(output("skip_input(3); print(read(int))", b"1\n2\n3 4\n"), ["4"])

    def test_the_count_may_be_a_keyword(self):
        self.assertEqual(output("skip_input(n=2); print(read(int))", b"1 2 3\n"), ["3"])

    def test_zero_takes_nothing(self):
        self.assertEqual(output("skip_input(0); print(read(int))", b"7\n"), ["7"])

    def test_zero_needs_no_input(self):
        self.assertEqual(output("print(repr(skip_input(0)))", b""), ["None"])

    def test_it_returns_nothing(self):
        self.assertEqual(output("print(repr(skip_input()))", b"1\n"), ["None"])
        self.assertEqual(output("print(repr(skip_input_ln()))", b"1\n"), ["None"])

    def test_tokens_are_not_parsed(self):
        self.assertEqual(output("skip_input(); print(read(int))", b"not_a_number 5\n"), ["5"])

    def test_past_the_end_is_eoferror(self):
        self.assertEqual(raises("skip_input()", b""), "EOFError")
        self.assertEqual(raises("skip_input(3)", b"1 2\n"), "EOFError")
        self.assertEqual(raises("skip_input_ln()", b"\n  \n"), "EOFError")

    def test_a_line_is_discarded(self):
        self.assertEqual(output("skip_input_ln(); print(read(int))", b"1 2 3\n4\n"), ["4"])

    def test_the_rest_of_a_line_is_discarded_after_a_token(self):
        self.assertEqual(output("read(int); skip_input_ln(); print(read(int))", b"1 2\n3\n"), ["3"])

    def test_on_a_blank_line_it_takes_the_next_non_blank_one(self):
        # "skip_input_ln on a blank line consumes the next non-blank one instead."
        self.assertEqual(output("skip_input_ln(); print(read(int))", b"\n\n1 2\n3\n"), ["3"])

    def test_skip_input_ln_takes_no_argument(self):
        self.assertEqual(raises("skip_input_ln(1)", b"1\n"), "TypeError")


class OneCursor(unittest.TestCase):
    def test_every_reader_shares_one_cursor(self):
        program = """
print(read(int))
print(repr(read(str, 2)))
print(repr(readln(int, list)))
skip_input()
print(repr(list(readln(str))))
skip_input_ln()
print(read(float))
"""
        stdin = b"1 a b 2 3\n4 c d\n5 6\n7.5\n"
        self.assertEqual(
            output(program, stdin),
            ["1", "['a', 'b']", "[2, 3]", "['c', 'd']", "7.5"],
        )

    def test_end_of_line_left_by_a_token_is_not_an_empty_line(self):
        program = "print(read(int)); print(repr(readln(int, list)))"
        self.assertEqual(output(program, b"1\n2 3\n"), ["1", "[2, 3]"])


class Whitespace(unittest.TestCase):
    def test_token_and_line_readers_agree_on_every_whitespace_character(self):
        # str.isspace is the definition the tokenizer's comment commits to.
        spaces = [chr(c) for c in range(sys.maxunicode + 1) if chr(c).isspace()]
        stdin = "".join(f"a{ch}b\n" for ch in spaces).encode("utf-8", "surrogatepass")
        program = f"""
for _ in range({len(spaces)}):
    x = read(str)
    y = read(str)
    print(x == 'a' and y == 'b')
"""
        self.assertEqual(output(program, stdin), ["True"] * len(spaces))

        # A newline ends the line, so it alone is not a separator inside one.
        inside_a_line = [ch for ch in spaces if ch != "\n"]
        stdin = "".join(f"a{ch}b\n" for ch in inside_a_line).encode("utf-8", "surrogatepass")
        program = f"""
for _ in range({len(inside_a_line)}):
    print(readln(str, list) == ['a', 'b'])
"""
        self.assertEqual(output(program, stdin), ["True"] * len(inside_a_line))


COUNT_CALLS = """
calls = 0
def count(frame, event, arg):
    global calls
    if event in ("call", "c_call"):
        calls += 1
"""


class ReadCost(unittest.TestCase):
    """A line is split once, and its tokens handed out of the list: what a token
    costs is the caller's cast, not a search of the line for its two ends."""

    TOKENS = 20_000
    LINES = 20

    def stdin(self):
        per_line = self.TOKENS // self.LINES
        return b"".join(b" ".join(b"%d" % (line * per_line + i) for i in range(per_line)) + b"\n" for line in range(self.LINES))

    def calls(self, statement):
        program = f"{COUNT_CALLS}sys.setprofile(count)\n{statement}\nsys.setprofile(None)\nprint(calls, total)"
        calls, total = output(program, self.stdin())[0].split()
        return int(calls), int(total)

    def test_n_tokens_cost_a_few_calls_a_line(self):
        calls, total = self.calls(f"total = sum(read(int, {self.TOKENS}))")
        self.assertEqual(total, self.TOKENS * (self.TOKENS - 1) // 2)
        self.assertLess(calls, 20 * self.LINES)

    def test_skipping_n_tokens_costs_a_few_calls_a_line(self):
        calls, total = self.calls(f"skip_input({self.TOKENS - 1}); total = read(int)")
        self.assertEqual(total, self.TOKENS - 1)
        self.assertLess(calls, 20 * self.LINES)

    def test_one_token_at_a_time_costs_two_calls_each(self):
        calls, total = self.calls(f"total = 0\nfor _ in range({self.TOKENS}): total += read(int)")
        self.assertEqual(total, self.TOKENS * (self.TOKENS - 1) // 2)
        self.assertLess(calls, 2 * self.TOKENS + 20 * self.LINES)


class Interactive(unittest.TestCase):
    """The comment in common.py: reading must not wait for end of input."""

    def expect_line(self, process, deadline):
        # select rather than a bare readline: a reader that buffers everything
        # would block here for ever, and the test must fail instead.
        ready, _, _ = select.select([process.stdout], [], [], deadline)
        self.assertTrue(ready, "the reader waited for more input than it needed")
        return process.stdout.readline().decode().strip()

    def test_a_token_is_answered_before_more_input_arrives(self):
        program = HEADER + "print(read(int), flush=True)\nprint(read(int), flush=True)\n"
        with subprocess.Popen(
            [sys.executable, "-c", program],
            stdin=subprocess.PIPE,
            stdout=subprocess.PIPE,
            env=environment("utf-8"),
        ) as process:
            process.stdin.write(b"1\n")
            process.stdin.flush()
            self.assertEqual(self.expect_line(process, TIMEOUT_SECONDS), "1")
            process.stdin.write(b"2\n")
            process.stdin.close()
            self.assertEqual(self.expect_line(process, TIMEOUT_SECONDS), "2")
            process.wait(TIMEOUT_SECONDS)
        self.assertEqual(process.returncode, 0)


if __name__ == "__main__":
    unittest.main()
