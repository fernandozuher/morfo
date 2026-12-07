"""sign, trailing_zeros and minmax: docs/modules/math.md."""

import dis
import decimal
import fractions
import itertools
import math
import random
import unittest

from morfo import minmax, sign, trailing_zeros


class Sign(unittest.TestCase):
    def test_the_three_answers(self):
        self.assertEqual([sign(-9), sign(-1), sign(0), sign(1), sign(9)], [-1, -1, 0, 1, 1])

    def test_the_result_type_is_int(self):
        for n in (-5, 0, 5, True, False):
            with self.subTest(n=n):
                self.assertIs(type(sign(n)), int)

    def test_bool_is_an_int(self):
        self.assertEqual((sign(True), sign(False)), (1, 0))

    def test_an_int_subclass(self):
        class Small(int):
            pass

        self.assertIs(type(sign(Small(-3))), int)
        self.assertEqual(sign(Small(-3)), -1)

    def test_no_branches(self):
        # math.md's row "branches": none in Python; `(n > 0) - (n < 0)`.
        for instruction in dis.get_instructions(sign):
            self.assertNotIn("JUMP", instruction.opname, instruction)
            self.assertNotIn("FOR_ITER", instruction.opname)

    def test_positional_only(self):
        with self.assertRaises(TypeError):
            sign(n=1)


def trailing_reference(n):
    """Counted by division, not by the mask the library uses."""
    count = 0
    while n % 2 == 0:
        n //= 2
        count += 1
    return count


class TrailingZeros(unittest.TestCase):
    def test_small_values_against_the_reference(self):
        for n in range(1, 4096):
            self.assertEqual(trailing_zeros(n), trailing_reference(n), n)

    def test_powers_and_their_neighbours(self):
        for k in range(0, 200):
            self.assertEqual(trailing_zeros(1 << k), k)
            self.assertEqual(trailing_zeros((1 << k) * 3), k)

    def test_the_answer_is_an_int(self):
        self.assertIs(type(trailing_zeros(8)), int)

    def test_a_bool_is_an_int(self):
        self.assertEqual(trailing_zeros(True), 0)

    def test_zero_is_valueerror(self):
        with self.assertRaises(ValueError):
            trailing_zeros(0)
        with self.assertRaises(ValueError):
            trailing_zeros(False)

    def test_negative_is_valueerror(self):
        for n in (-1, -8, -(1 << 100)):
            with self.subTest(n=n), self.assertRaises(ValueError):
                trailing_zeros(n)

    def test_positional_only(self):
        with self.assertRaises(TypeError):
            trailing_zeros(n=4)


class OnlyLtGt:
    """minmax compares with < and > and nothing else."""

    def __init__(self, value):
        self.value = value

    def __lt__(self, other):
        return self.value < other.value

    def __gt__(self, other):
        return self.value > other.value

    def __eq__(self, other):
        raise AssertionError("== was asked")

    __hash__ = None

    def __le__(self, other):
        raise AssertionError("<= was asked")

    def __ge__(self, other):
        raise AssertionError(">= was asked")


class MinMax(unittest.TestCase):
    def test_the_result_is_a_tuple(self):
        result = minmax([3, 1, 2])
        self.assertIs(type(result), tuple)
        self.assertEqual(result, (1, 3))

    def test_every_iterable(self):
        self.assertEqual(minmax("morfo"), ("f", "r"))
        self.assertEqual(minmax((3, 1)), (1, 3))
        self.assertEqual(minmax({3, 1, 2}), (1, 3))
        self.assertEqual(minmax({3: "x", 1: "y"}), (1, 3))
        self.assertEqual(minmax(range(5, 0, -1)), (1, 5))

    def test_a_generator_once(self):
        self.assertEqual(minmax(x * x - 4 * x for x in range(6)), (-4, 5))

    def test_a_single_element_is_both(self):
        value = object()
        result = minmax([value])
        self.assertIs(result[0], value)
        self.assertIs(result[1], value)

    def test_ties_keep_the_first_of_each(self):
        a, b, c, d = 2, 1.0, 1, 2.0
        lo, hi = minmax([a, b, c, d])
        self.assertIs(lo, b)
        self.assertIs(hi, a)

    def test_ties_on_objects(self):
        class V:
            def __init__(self, x):
                self.x = x

            def __lt__(self, other):
                return self.x < other.x

            def __gt__(self, other):
                return self.x > other.x

        a, b, c = V(5), V(1), V(5)
        lo, hi = minmax([a, b, c, V(1)])
        self.assertIs(lo, b)
        self.assertIs(hi, a)

    def test_empty_is_valueerror(self):
        for empty in ([], (), "", iter([]), (x for x in ())):
            with self.subTest(type(empty).__name__), self.assertRaises(ValueError):
                minmax(empty)

    def test_only_less_and_greater_are_asked(self):
        values = [OnlyLtGt(v) for v in [3, 1, 4, 1, 5]]
        lo, hi = minmax(values)
        self.assertEqual((lo.value, hi.value), (1, 5))

    def test_a_class_with_only_less_than_is_enough(self):
        # > falls back to the reflected < of the other operand, as it does for max.
        class OnlyLt:
            def __init__(self, x):
                self.x = x

            def __lt__(self, other):
                return self.x < other.x

        lo, hi = minmax([OnlyLt(2), OnlyLt(1), OnlyLt(3)])
        self.assertEqual((lo.x, hi.x), (1, 3))

    def test_nan_as_the_builtins(self):
        # "(min(xs), max(xs)) on any input, NaN included": the builtins are the reference.
        nan = float("nan")
        alphabet = [nan, 1.0, 2.0, math.inf, -math.inf]
        for n in range(1, 6):
            for values in itertools.product(alphabet, repeat=n):
                got = minmax(values)
                expected = (min(values), max(values))
                self.assertEqual(repr(got), repr(expected), values)
                self.assertIs(got[0], expected[0])
                self.assertIs(got[1], expected[1])

    def test_incomparable_elements_raise_as_the_builtins(self):
        with self.assertRaises(TypeError):
            min([1, "a"])
        with self.assertRaises(TypeError):
            minmax([1, "a"])

    def test_mixed_numeric_types(self):
        d, f = decimal.Decimal("2.5"), fractions.Fraction(5, 2)
        lo, hi = minmax([d, f, 1, 3.0])
        self.assertEqual(lo, 1)
        self.assertEqual(hi, 3.0)

    def test_random_against_the_builtins(self):
        generator = random.Random(1912)
        for _ in range(300):
            values = [generator.randint(-5, 5) for _ in range(generator.randint(1, 25))]
            self.assertEqual(minmax(iter(values)), (min(values), max(values)), values)

    def test_positional_only(self):
        with self.assertRaises(TypeError):
            minmax(values=[1])


if __name__ == "__main__":
    unittest.main()
