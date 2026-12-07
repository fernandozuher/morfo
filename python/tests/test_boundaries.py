"""Boundaries, for Python: huge ints, negative and enormous counts,
hostile input through a real process, and recursion depth."""

import inspect
import random
import sys
import unittest

from morfo import (
    binary_search,
    count_if,
    distinct,
    group_by,
    mismatch,
    minmax,
    nth_element,
    reduce_many,
    search,
    sign,
    trailing_zeros,
    unique_by,
    with_char_at,
)
from counting import adversary
from proc import output, raises, run

HUGE = 10**5000


class HugeIntegers(unittest.TestCase):
    def test_sign_has_no_width(self):
        self.assertEqual([sign(HUGE), sign(-HUGE), sign(2**63), sign(-(2**63) - 1)], [1, -1, 1, -1])

    def test_trailing_zeros_has_no_width(self):
        self.assertEqual(trailing_zeros(1 << 100_000), 100_000)
        self.assertEqual(trailing_zeros(7 << 100_001), 100_001)
        self.assertEqual(trailing_zeros(2**64), 64)
        self.assertEqual(trailing_zeros(2**31), 31)
        self.assertEqual(trailing_zeros(HUGE), 5000)

    def test_trailing_zeros_of_a_huge_negative_is_an_error(self):
        with self.assertRaises(ValueError):
            trailing_zeros(-HUGE)

    def test_comparisons_across_any_magnitude(self):
        values = [HUGE, -HUGE, 0, HUGE + 1]
        self.assertEqual(minmax(values), (-HUGE, HUGE + 1))
        self.assertEqual(nth_element(list(values), 3), HUGE + 1)
        self.assertIs(binary_search(sorted(values), HUGE + 1), True)
        self.assertIs(binary_search(sorted(values), HUGE + 2), False)
        self.assertEqual(search(values, [0, HUGE + 1]), 2)
        self.assertEqual(mismatch([HUGE, HUGE], [HUGE, HUGE + 1]), 1)

    def test_grouping_and_deduplicating_huge_keys(self):
        self.assertEqual(distinct([HUGE, HUGE, -HUGE]), [HUGE, -HUGE])
        self.assertEqual(group_by([1, 2, 3], lambda x: HUGE), {HUGE: [1, 2, 3]})
        self.assertEqual(unique_by([HUGE, HUGE, 1], lambda x: x), [HUGE, 1])
        self.assertEqual(count_if([HUGE, 1], lambda x: x > 2**64), 1)

    def test_reduce_many_grows_past_any_word(self):
        result = reduce_many(range(1, 51), lambda a, v: a * v, 1, lambda a, v: a + v, 0)
        self.assertEqual(result[1], 1275)
        expected = 1
        for i in range(2, 51):
            expected *= i
        self.assertEqual(result[0], expected)

    def test_a_huge_int_token_within_cpythons_limit(self):
        digits = "9" * 4300
        self.assertEqual(output("print(read(int))", digits.encode() + b"\n"), [digits])

    def test_past_cpythons_limit_it_is_what_the_cast_raises(self):
        # Python's int() refuses more than 4300 digits by default.
        self.assertEqual(raises("read(int)", b"9" * 4301 + b"\n"), "ValueError")


class Counts(unittest.TestCase):
    def test_a_negative_count_takes_nothing(self):
        # The docs say nothing of a negative n; whatever happens, no token goes.
        for call in ("read(int, -1)", "read(str, -100)", "skip_input(-1)", "skip_input(-(10**30))"):
            program = f"""
try:
    {call}
except Exception:
    pass
print(read(int))
"""
            with self.subTest(call):
                self.assertEqual(output(program, b"7\n"), ["7"])

    def test_an_enormous_count_stops_at_end_of_input(self):
        for call in ("read(int, 10**30)", "read(str, 2**64)", "skip_input(10**30)"):
            with self.subTest(call):
                self.assertEqual(raises(call, b"1 2 3\n"), "EOFError")

    def test_an_enormous_count_allocates_nothing_up_front(self):
        # The program fails, cleanly, rather than asking for memory: no MemoryError.
        self.assertEqual(raises("read(int, sys.maxsize)", b"1\n"), "EOFError")

    def test_a_count_that_is_not_an_integer_is_typeerror(self):
        for call in ("read(int, 1.5)", "read(int, '2')", "skip_input(2.0)", "skip_input('2')"):
            with self.subTest(call):
                self.assertEqual(raises(call, b"1 2 3\n"), "TypeError")

    def test_huge_indices_are_out_of_range_not_overflow(self):
        for k in (10**30, -(10**30), sys.maxsize + 1):
            with self.subTest(k=k), self.assertRaises(IndexError):
                nth_element([1, 2, 3], k)
            with self.subTest(k=k), self.assertRaises(IndexError):
                with_char_at("abc", k, "x")


class HostileInput(unittest.TestCase):
    def test_a_very_long_token_whole(self):
        token = b"a" * 3_000_000
        program = "t = read(str); print(len(t)); print(read(int))"
        self.assertEqual(output(program, token + b" 5\n"), ["3000000", "5"])

    def test_a_very_long_token_skipped(self):
        program = "skip_input(); print(read(int))"
        self.assertEqual(output(program, b"z" * 3_000_000 + b"\n5\n"), ["5"])

    def test_a_very_long_line_by_tokens(self):
        n = 100_000
        stdin = (" ".join(str(i) for i in range(n)) + "\n").encode()
        program = f"values = read(int, {n}); print(len(values), values[0], values[-1])"
        self.assertEqual(output(program, stdin), [f"{n} 0 {n - 1}"])

    def test_a_very_long_line_as_a_lazy_map(self):
        n = 100_000
        stdin = (" ".join(["3"] * n) + "\n").encode()
        program = "it = readln(int); print(sum(it))"
        self.assertEqual(output(program, stdin), [str(3 * n)])

    def test_many_lines_of_one_token(self):
        n = 50_000
        stdin = "".join(f"{i}\n" for i in range(n)).encode()
        program = f"values = read(int, {n}); print(len(values), values[-1])"
        self.assertEqual(output(program, stdin), [f"{n} {n - 1}"])

    def test_a_long_run_of_blanks_before_a_token(self):
        self.assertEqual(output("print(read(int))", b" " * 2_000_000 + b"8\n"), ["8"])
        self.assertEqual(output("print(read(int))", b"\n" * 200_000 + b"8\n"), ["8"])
        self.assertEqual(output("print(readln(int, list))", b"\n \n" * 100_000 + b"8 9\n"), ["[8, 9]"])

    def test_blank_lines_do_not_recurse(self):
        program = "sys.setrecursionlimit(40); print(read(int)); print(read(int))"
        self.assertEqual(output(program, b"1\n" + b"\n" * 300_000 + b"2\n"), ["1", "2"])

    def test_nul_is_an_ordinary_character_of_a_token(self):
        self.assertEqual(output("print(repr(read(str)))", b"1\x002 3\n"), ["'1\\x002'"])
        self.assertEqual(output("print(repr(readln(str, list)))", b"1\x002 3\n"), ["['1\\x002', '3']"])
        self.assertEqual(output("skip_input(); print(read(int))", b"1\x002 3\n"), ["3"])

    def test_a_token_with_nul_does_not_parse_as_a_number(self):
        self.assertEqual(raises("read(int)", b"1\x002\n"), "ValueError")
        self.assertEqual(raises("read(float)", b"1\x00\n"), "ValueError")

    def test_invalid_utf8_under_surrogateescape_is_carried_through(self):
        program = "print(repr(read(str)))"
        self.assertEqual(
            output(program, b"\xff\xfe\n", encoding="utf-8:surrogateescape"),
            ["'\\udcff\\udcfe'"],
        )

    def test_invalid_utf8_under_strict_decoding_is_what_the_stream_raises(self):
        # Where a strict stdin rejects the bytes, the reader must say so and not hang.
        self.assertEqual(raises("read(str)", b"\xff\n", encoding="utf-8:strict"), "UnicodeDecodeError")
        self.assertEqual(raises("readln(str, list)", b"\xff\n", encoding="utf-8:strict"), "UnicodeDecodeError")

    def test_invalid_utf8_ends_the_process_cleanly_under_either_handler(self):
        for handler in ("strict", "surrogateescape"):
            with self.subTest(handler):
                done = run("try:\n    print(repr(read(str)))\nexcept Exception:\n    print('!')\n",
                           b"\xc3(\n", encoding=f"utf-8:{handler}")
                self.assertEqual(done.returncode, 0)


class RecursionDepth(unittest.TestCase):
    def test_nth_element_needs_no_stack_for_its_narrowing(self):
        values = list(range(20_000))
        random.Random(1).shuffle(values)
        depth = len(inspect.stack())
        before = sys.getrecursionlimit()
        sys.setrecursionlimit(depth + 8)
        try:
            for n in (2, 10, 1000, 20_000):
                copy = values[:n]
                self.assertEqual(nth_element(copy, n // 2), sorted(values[:n])[n // 2])
        finally:
            sys.setrecursionlimit(before)

    def test_nth_element_on_a_pathological_input_needs_no_stack_either(self):
        values = adversary(5000)
        depth = len(inspect.stack())
        before = sys.getrecursionlimit()
        sys.setrecursionlimit(depth + 8)
        try:
            nth_element(values, len(values) // 2)
        finally:
            sys.setrecursionlimit(before)
        self.assertEqual(len(values), 5000)


if __name__ == "__main__":
    unittest.main()
