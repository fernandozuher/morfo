"""binary_search, search and mismatch on what their signatures take: docs/modules/search.md."""

import array
import collections.abc
import decimal
import fractions
import itertools
import math
import unittest

from morfo import binary_search, mismatch, search


class Seq(collections.abc.Sequence):
    """A Sequence of the caller's own: only __len__ and __getitem__."""

    def __init__(self, items):
        self.items = list(items)

    def __len__(self):
        return len(self.items)

    def __getitem__(self, index):
        return self.items[index]


class OnlyLtEq:
    """Refuses everything but < and ==, the two the doc allows binary_search."""

    def __init__(self, value):
        self.value = value

    def __lt__(self, other):
        return self.value < other.value

    def __eq__(self, other):
        return self.value == other.value

    def __ne__(self, other):
        raise AssertionError("!= was asked")

    __hash__ = None

    def __gt__(self, other):
        raise AssertionError("> was asked")

    def __le__(self, other):
        raise AssertionError("<= was asked")

    def __ge__(self, other):
        raise AssertionError(">= was asked")


class BinarySearchTypes(unittest.TestCase):
    def test_every_sequence_type(self):
        cases = [
            ([1, 3, 5], 3, True),
            ([1, 3, 5], 4, False),
            ((1, 3, 5), 5, True),
            ((1, 3, 5), 2, False),
            ("acegi", "c", True),
            ("acegi", "b", False),
            (b"ace", 99, True),
            (b"ace", 98, False),
            (bytearray(b"ace"), 97, True),
            (range(0, 100, 5), 35, True),
            (range(0, 100, 5), 36, False),
            (array.array("i", [1, 3, 5]), 5, True),
            (array.array("d", [0.5, 1.5]), 1.5, True),
            (Seq([1, 3, 5]), 3, True),
            (Seq([1, 3, 5]), 6, False),
            (["a", "ab", "b"], "ab", True),
            ([(1, "a"), (1, "b"), (2, "a")], (1, "b"), True),
            ([(1, "a"), (1, "b"), (2, "a")], (1, "c"), False),
        ]
        for values, x, expected in cases:
            with self.subTest(values=values, x=x):
                self.assertIs(binary_search(values, x), expected)

    def test_numeric_tower_equality(self):
        values = [1, 2.5, decimal.Decimal(3), 4]
        self.assertIs(binary_search([1, 2.5, 3, 4], fractions.Fraction(5, 2)), True)
        self.assertIs(binary_search(values, 3.0), True)
        self.assertIs(binary_search([1, 2, 3], True), True)

    def test_a_value_above_every_element_is_not_an_index_error(self):
        self.assertIs(binary_search([1, 2, 3], 9), False)

    def test_empty_of_any_type(self):
        for empty in ([], (), "", b"", range(0), Seq([])):
            with self.subTest(empty=empty):
                self.assertIs(binary_search(empty, 1), False)

    def test_only_less_than_and_equality_are_asked(self):
        values = [OnlyLtEq(v) for v in [1, 3, 3, 5, 8]]
        self.assertIs(binary_search(values, OnlyLtEq(3)), True)
        self.assertIs(binary_search(values, OnlyLtEq(4)), False)
        self.assertIs(binary_search(values, OnlyLtEq(9)), False)

    def test_a_nan_is_never_found(self):
        nan = float("nan")
        for values in ([nan], [1.0, nan], [nan, 2.0], [nan, nan]):
            with self.subTest(values=values):
                self.assertIs(binary_search(values, nan), False)

    def test_unsorted_input_never_raises(self):
        # "an unsorted sequence gives an unspecified answer, never a crash".
        for n in range(6):
            for values in itertools.permutations(range(n)):
                for x in range(-1, n + 1):
                    self.assertIn(binary_search(list(values), x), (True, False))

    def test_the_input_is_left_alone(self):
        values = [1, 2, 3]
        binary_search(values, 2)
        self.assertEqual(values, [1, 2, 3])

    def test_positional_only(self):
        with self.assertRaises(TypeError):
            binary_search(values=[1], x=1)


class SearchTypes(unittest.TestCase):
    def test_every_sequence_type(self):
        cases = [
            ([1, 2, 3, 2, 3], [2, 3], 1),
            ((1, 2, 3), (3,), 2),
            ("hello world", "o w", 4),
            ("hello", "xyz", -1),
            (b"abcabc", b"ca", 2),
            (bytearray(b"abc"), b"bc", 1),
            (range(10), range(4, 7), 4),
            (range(10), [4, 6], -1),
            (array.array("i", [1, 2, 3]), array.array("i", [2, 3]), 1),
            (Seq("abc"), Seq("bc"), 1),
            ([1, 2, 3], (2, 3), 1),
            ("abc", ["b", "c"], 1),
            (["x", 1, None], [1, None], 1),
        ]
        for values, sub, expected in cases:
            with self.subTest(values=values, sub=sub):
                self.assertEqual(search(values, sub), expected)

    def test_empty_sub_is_found_at_zero(self):
        for values, sub in (([1, 2], []), ("abc", ""), ([], []), ("", ""), ([1], ()), (Seq([]), Seq([]))):
            with self.subTest(values=values, sub=sub):
                self.assertEqual(search(values, sub), 0)

    def test_sub_longer_than_values_is_not_found(self):
        self.assertEqual(search([1], [1, 1]), -1)
        self.assertEqual(search("", "a"), -1)
        self.assertEqual(search(Seq([1]), Seq([1, 2])), -1)

    def test_the_first_occurrence(self):
        self.assertEqual(search([1, 1, 1, 2, 1, 1, 2], [1, 2]), 2)

    def test_equality_is_pythons(self):
        self.assertEqual(search([1, 2.0, True], [1.0, 2, 1]), 0)

    def test_a_nan_is_never_equal_even_to_itself(self):
        nan = float("nan")
        self.assertEqual(search([nan], [nan]), -1)
        self.assertEqual(search([1.0, nan], [nan]), -1)

    def test_only_equality_is_asked(self):
        hay = [OnlyLtEq(v) for v in [1, 2, 3]]
        self.assertEqual(search(hay, [OnlyLtEq(2), OnlyLtEq(3)]), 1)
        self.assertEqual(search(hay, [OnlyLtEq(3), OnlyLtEq(3)]), -1)

    def test_a_matching_run_up_against_the_end(self):
        self.assertEqual(search([0, 1, 2], [2]), 2)
        self.assertEqual(search([0, 1, 2], [1, 2]), 1)

    def test_the_inputs_are_left_alone(self):
        values, sub = [1, 2, 3], [2]
        search(values, sub)
        self.assertEqual((values, sub), ([1, 2, 3], [2]))

    def test_positional_only(self):
        with self.assertRaises(TypeError):
            search(values=[1], sub=[1])


class MismatchTypes(unittest.TestCase):
    def test_every_sequence_type(self):
        cases = [
            ([1, 2, 3], [1, 2, 9], 2),
            ((1, 2), (1, 2), 2),
            ("abc", "abd", 2),
            ("abc", "abc", 3),
            (b"ab", b"ax", 1),
            (bytearray(b"ab"), b"ab", 2),
            (range(5), [0, 1, 2], 3),
            (array.array("i", [1, 2]), [1, 3], 1),
            (Seq([1, 2]), Seq([1, 2, 3]), 2),
            ([1, 2], (1, 2), 2),
            ("ab", ["a", "z"], 1),
        ]
        for a, b, expected in cases:
            with self.subTest(a=a, b=b):
                self.assertEqual(mismatch(a, b), expected)

    def test_the_answer_is_an_int_never_none(self):
        for a, b in (([], []), ([1], []), ([], [1]), ([1], [1]), ([1], [1, 2]), ([1], [2])):
            with self.subTest(a=a, b=b):
                got = mismatch(a, b)
                self.assertIs(type(got), int)
                self.assertGreaterEqual(got, 0)
                self.assertLessEqual(got, min(len(a), len(b)))

    def test_equal_sequences_give_the_common_length(self):
        self.assertEqual(mismatch([1, 2, 3], (1, 2, 3)), 3)
        self.assertEqual(mismatch("", ""), 0)

    def test_either_empty_gives_zero(self):
        self.assertEqual(mismatch([], [1, 2]), 0)
        self.assertEqual(mismatch([1, 2], []), 0)
        self.assertEqual(mismatch("", "a"), 0)

    def test_equality_is_pythons(self):
        self.assertEqual(mismatch([1, 2.0, True], [1.0, 2, 1]), 3)
        self.assertEqual(mismatch([1], [decimal.Decimal(1)]), 1)

    def test_a_nan_differs_even_from_itself(self):
        nan = float("nan")
        self.assertEqual(mismatch([nan], [nan]), 0)

    def test_the_inputs_are_left_alone(self):
        a, b = [1], [1]
        mismatch(a, b)
        self.assertEqual((a, b), ([1], [1]))

    def test_positional_only(self):
        with self.assertRaises(TypeError):
            mismatch(a=[], b=[])


if __name__ == "__main__":
    unittest.main()
