"""or_if_falsy and or_if_none: docs/modules/nullish.md, the falsy set and Python's rule."""

import array
import collections
import decimal
import fractions
import math
import numbers
import unittest

from morfo import or_if_falsy, or_if_none

D = decimal.Decimal
F = fractions.Fraction


class Yes:
    def __bool__(self):
        return True


class No:
    def __bool__(self):
        return False


class Empty:
    def __len__(self):
        return 0


class Filled:
    def __len__(self):
        return 3


class TruthyWhenEmpty:
    """__bool__ decides for a type that defines both."""

    def __bool__(self):
        return True

    def __len__(self):
        return 0


class FalsyWhenFilled:
    def __bool__(self):
        return False

    def __len__(self):
        return 3


class Inherits(No):
    pass


class Plain:
    pass


FALSY = [
    None, False, 0, 0.0, -0.0, 0j, complex(0.0, -0.0), D(0), D("-0"), D("0.00"), F(0), F(0, 5),
    "", b"", bytearray(), memoryview(b""), [], (), {}, set(), frozenset(), range(0), range(5, 5),
    collections.deque(), collections.OrderedDict(), collections.defaultdict(list),
    collections.Counter(), array.array("i"), {}.keys(), {}.values(), {}.items(),
    collections.namedtuple("Pt0", [])(),
    No(), Empty(), FalsyWhenFilled(), Inherits(),
]

TRUTHY = [
    True, 1, -1, 0.5, math.inf, -math.inf, 1j, D(1), D("0.1"), F(1, 3),
    " ", "0", "False", b"\x00", bytearray(b"\x00"), [0], [[]], (None,), {0: 0}, {0}, frozenset({0}),
    range(1), collections.deque([0]), array.array("i", [0]),
    {0: 0}.keys(), {0: 0}.values(), {0: 0}.items(),
    Yes(), Filled(), TruthyWhenEmpty(), Plain(), object(), int, len,
]


class OrIfFalsy(unittest.TestCase):
    def test_everything_in_the_falsy_set_gives_way(self):
        fallback = object()
        for value in FALSY:
            with self.subTest(repr(value)):
                self.assertIs(or_if_falsy(value, fallback), fallback)

    def test_everything_else_is_returned_itself(self):
        fallback = object()
        for value in TRUTHY:
            with self.subTest(repr(value)):
                self.assertIs(or_if_falsy(value, fallback), value)

    def test_nan_is_truthy(self):
        nan = float("nan")
        self.assertIs(or_if_falsy(nan, 5), nan)
        dnan = D("NaN")
        self.assertIs(or_if_falsy(dnan, 5), dnan)

    def test_a_numeric_type_of_its_own_with_no_protocol_keeps_its_zero(self):
        # "any numeric type's zero": a Number with neither __bool__ nor __len__.
        class Plain(numbers.Number):
            def __init__(self, value):
                self.value = value

            def __eq__(self, other):
                return self.value == other

        self.assertEqual(or_if_falsy(Plain(0), 1), 1)
        two = Plain(2)
        self.assertIs(or_if_falsy(two, 1), two)

    def test_the_first_passing_argument_wins(self):
        self.assertEqual(or_if_falsy(0, "", None, [], "x", 2), "x")
        self.assertEqual(or_if_falsy(1, 2, 3), 1)

    def test_mixed_types(self):
        self.assertEqual(or_if_falsy(0, "Bon Appetit"), "Bon Appetit")
        self.assertEqual(or_if_falsy("", [], 7.5), 7.5)
        self.assertEqual(or_if_falsy(None, (1, "a")), (1, "a"))

    def test_the_last_argument_when_all_are_falsy(self):
        last = []
        self.assertIs(or_if_falsy(0, "", None, last), last)
        self.assertIs(or_if_falsy(None), None)
        self.assertEqual(repr(or_if_falsy(0, -0.0)), "-0.0")
        self.assertEqual(or_if_falsy(""), "")

    def test_no_arguments_at_all(self):
        self.assertIsNone(or_if_falsy())

    def test_a_single_truthy_argument(self):
        value = [1]
        self.assertIs(or_if_falsy(value), value)

    def test_bool_is_asked_before_len(self):
        self.assertIsInstance(or_if_falsy(TruthyWhenEmpty(), 1), TruthyWhenEmpty)
        self.assertEqual(or_if_falsy(FalsyWhenFilled(), 1), 1)

    def test_the_rule_is_looked_up_on_the_type(self):
        instance = Plain()
        instance.__bool__ = lambda: False
        instance.__len__ = lambda: 0
        self.assertIs(or_if_falsy(instance, 1), instance)

    def test_later_arguments_are_not_asked(self):
        asked = []

        class Tracing:
            def __init__(self, name, truth):
                self.name, self.truth = name, truth

            def __bool__(self):
                asked.append(self.name)
                return self.truth

        or_if_falsy(Tracing("a", False), Tracing("b", True), Tracing("c", False))
        self.assertEqual(asked, ["a", "b"])

    def test_the_answer_is_always_a_callers_own_object(self):
        values = [0, "", [], None, "x"]
        self.assertIs(or_if_falsy(*values), values[4])


class OrIfNone(unittest.TestCase):
    def test_only_none_gives_way(self):
        # Every falsy value but None is a value.
        fallback = object()
        for value in FALSY:
            if value is None:
                continue
            with self.subTest(repr(value)):
                self.assertIs(or_if_none(value, fallback), value)

    def test_the_doc_examples(self):
        self.assertEqual(or_if_none(None, 0, 10), 0)
        self.assertEqual(or_if_none("", "default"), "")
        self.assertEqual(or_if_none(None, "default"), "default")

    def test_mixed_types(self):
        self.assertEqual(or_if_none(None, None, "x", 1), "x")
        self.assertEqual(or_if_none(None, [], 1), [])
        self.assertIs(or_if_none(None, False, 1), False)

    def test_none_when_no_argument_passes(self):
        self.assertIsNone(or_if_none(None))
        self.assertIsNone(or_if_none(None, None, None))

    def test_no_arguments_at_all(self):
        self.assertIsNone(or_if_none())

    def test_it_asks_identity_and_nothing_else(self):
        class Hostile:
            def __bool__(self):
                raise AssertionError("__bool__ was asked")

            def __eq__(self, other):
                raise AssertionError("__eq__ was asked")

            def __len__(self):
                raise AssertionError("__len__ was asked")

            __hash__ = None

        value = Hostile()
        self.assertIs(or_if_none(None, value, 1), value)

    def test_nan_is_a_value(self):
        nan = float("nan")
        self.assertIs(or_if_none(nan, 5), nan)


if __name__ == "__main__":
    unittest.main()
