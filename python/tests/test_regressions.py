"""One test per bug the suite found in the Python port, each failing before its fix."""

import decimal
import importlib.resources
import unittest

import morfo


class OrIfFalsyAsksTheTypeFirst(unittest.TestCase):
    """nullish.md: Python asks __bool__ and then __len__, and NaN is truthy in all ten."""

    def test_a_signaling_nan_does_not_raise(self):
        snan = decimal.Decimal("sNaN")
        self.assertIs(morfo.or_if_falsy(snan, 5), snan)

    def test_a_str_subclass_answers_for_itself(self):
        class Falsy(str):
            def __bool__(self):
                return False

        self.assertEqual(morfo.or_if_falsy(Falsy("text"), 1), 1)

    def test_an_int_subclass_answers_for_itself(self):
        class TruthyZero(int):
            def __bool__(self):
                return True

        zero = TruthyZero(0)
        self.assertIs(morfo.or_if_falsy(zero, 1), zero)


class GroupByHashesOncePerElement(unittest.TestCase):
    """collections.md, group_by, cost: "one hash per element"; a new key was hashed twice."""

    def test_one_hash_per_element(self):
        hashed = [0]

        class Key:
            def __init__(self, k):
                self.k = k

            def __hash__(self):
                hashed[0] += 1
                return hash(self.k)

            def __eq__(self, other):
                return self.k == other.k

        for n, distinct_keys in ((1024, 1024), (2048, 2048), (2048, 16), (1024, 1)):
            hashed[0] = 0
            morfo.group_by(range(n), lambda x: Key(x % distinct_keys))
            self.assertEqual(hashed[0], n, (n, distinct_keys))


class BinarySearchAnswersABool(unittest.TestCase):
    """search.md: binary_search(...) -> bool; the result of == leaked through."""

    def test_the_answer_is_a_bool_whatever_equality_returns(self):
        class Element:
            def __init__(self, value):
                self.value = value

            def __lt__(self, other):
                return self.value < other.value

            def __eq__(self, other):
                return "yes" if self.value == other.value else ""

            __hash__ = None

        values = [Element(1), Element(2)]
        self.assertIs(morfo.binary_search(values, Element(2)), True)
        self.assertIs(morfo.binary_search(values, Element(0)), False)
        self.assertIs(morfo.binary_search(values, Element(3)), False)


class EqualityOnly(unittest.TestCase):
    """mismatch's and unique_by's docstrings: elements and keys are compared with `==`."""

    class Key:
        """A type whose `!=` is not the opposite of its `==`."""

        def __init__(self, value):
            self.value = value

        def __eq__(self, other):
            return self.value == other.value

        def __ne__(self, other):
            raise AssertionError("!= was asked")

        __hash__ = None

    def test_mismatch_asks_equality(self):
        a = [self.Key(1), self.Key(2), self.Key(3)]
        b = [self.Key(1), self.Key(2), self.Key(9)]
        self.assertEqual(morfo.mismatch(a, b), 2)
        self.assertEqual(morfo.mismatch(a, a), 3)

    def test_unique_by_asks_equality(self):
        self.assertEqual(morfo.unique_by([1, 1, 2], self.Key), [1, 2])


class ThePackageSaysItIsTyped(unittest.TestCase):
    """PEP 561: without the marker a type checker ignores the annotations of an installed morfo."""

    def test_the_marker_is_beside_the_modules(self):
        self.assertTrue(importlib.resources.files(morfo).joinpath("py.typed").is_file())
