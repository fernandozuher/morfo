"""count_if, distinct, group_by, reduce_many, unique_by and nth_element, by what is
Python's own: docs/modules/collections.md. The integer cases are in the shared table."""

import collections
import decimal
import fractions
import itertools
import math
import operator
import random
import unittest

from morfo import count_if, distinct, group_by, nth_element, reduce_many, unique_by


class Live:
    """Counts its instances, to see what a function holds on to at once."""

    alive = 0
    peak = 0

    def __init__(self, value):
        self.value = value
        Live.alive += 1
        Live.peak = max(Live.peak, Live.alive)

    def __del__(self):
        Live.alive -= 1

    @classmethod
    def reset(cls):
        cls.alive = cls.peak = 0


class OnlyOnce:
    """An iterable that may be walked a single time."""

    def __init__(self, items):
        self.items = list(items)
        self.iterated = 0

    def __iter__(self):
        self.iterated += 1
        if self.iterated > 1:
            raise AssertionError("walked twice")
        return iter(self.items)


class CountIf(unittest.TestCase):
    def test_empty_is_zero(self):
        self.assertEqual(count_if([], bool), 0)
        self.assertEqual(count_if(iter([]), bool), 0)

    def test_empty_never_calls_the_predicate(self):
        def predicate(_):
            raise AssertionError("called")

        self.assertEqual(count_if((), predicate), 0)

    def test_any_iterable(self):
        even = lambda x: x % 2 == 0  # noqa: E731
        self.assertEqual(count_if([1, 2, 4], even), 2)
        self.assertEqual(count_if((2, 3), even), 1)
        self.assertEqual(count_if({2, 4}, even), 2)
        self.assertEqual(count_if({2: "a", 3: "b"}, even), 1)
        self.assertEqual(count_if(range(10), even), 5)
        self.assertEqual(count_if(map(int, "1234"), even), 2)

    def test_a_string_is_its_characters(self):
        self.assertEqual(count_if("hello", "l".__eq__), 2)

    def test_a_generator_is_walked_once(self):
        source = (x for x in range(5))
        self.assertEqual(count_if(source, lambda x: x < 3), 3)
        self.assertEqual(list(source), [])

    def test_an_infinite_source_cut_short_is_not_gathered_first(self):
        source = itertools.islice(itertools.count(), 5)
        self.assertEqual(count_if(source, lambda x: x >= 2), 3)

    def test_the_result_of_the_predicate_is_read_for_truth(self):
        answers = [[], [0], "", "a", 0, 2, None, {0: 0}, set(), 0.0, 0.5]
        self.assertEqual(count_if(answers, lambda x: x), 5)

    def test_a_predicate_answering_with_a_class_of_its_own(self):
        class Maybe:
            def __init__(self, truth):
                self.truth = truth

            def __bool__(self):
                return self.truth

        values = [Maybe(True), Maybe(False), Maybe(True)]
        self.assertEqual(count_if(values, lambda m: m), 2)

    def test_a_predicates_error_propagates(self):
        def predicate(x):
            if x == 2:
                raise KeyError("x")
            return True

        with self.assertRaises(KeyError):
            count_if([1, 2, 3], predicate)

    def test_the_input_is_left_alone(self):
        values = [1, 2, 3]
        count_if(values, bool)
        self.assertEqual(values, [1, 2, 3])

    def test_positional_only(self):
        with self.assertRaises(TypeError):
            count_if(values=[], predicate=bool)


class Distinct(unittest.TestCase):
    def test_empty(self):
        for empty in ([], (), "", iter([]), {}, set()):
            with self.subTest(type(empty).__name__):
                self.assertEqual(distinct(empty), [])

    def test_the_first_of_each_in_input_order(self):
        self.assertEqual(distinct(["b", "a", "b", "c", "a"]), ["b", "a", "c"])
        self.assertEqual(distinct((3, 1, 3)), [3, 1])

    def test_a_string_is_its_characters(self):
        self.assertEqual(distinct("banana"), ["b", "a", "n"])

    def test_a_dict_is_its_keys_and_a_generator_is_walked_once(self):
        self.assertEqual(distinct({2: "a", 1: "b"}), [2, 1])
        source = (x % 3 for x in range(9))
        self.assertEqual(distinct(source), [0, 1, 2])
        self.assertEqual(list(source), [])

    def test_a_new_list_every_time(self):
        values = [1, 2, 3]
        result = distinct(values)
        self.assertIsNot(result, values)
        self.assertEqual(result, values)

    def test_the_input_is_left_alone(self):
        values = [3, 1, 3, 2, 1]
        distinct(values)
        self.assertEqual(values, [3, 1, 3, 2, 1])

    def test_one_then_one_point_zero(self):
        result = distinct([1, 1.0])
        self.assertEqual(len(result), 1)
        self.assertIs(type(result[0]), int)
        result = distinct([1.0, 1])
        self.assertEqual(len(result), 1)
        self.assertIs(type(result[0]), float)

    def test_numbers_that_are_equal_across_types(self):
        d, f = decimal.Decimal(1), fractions.Fraction(1)
        self.assertEqual(distinct([True, 1, 1.0, d, f, 1 + 0j]), [True])
        self.assertIs(distinct([f, d, 1.0])[0], f)

    def test_zero_and_negative_zero_are_one_and_the_first_stays(self):
        self.assertEqual(math.copysign(1, distinct([-0.0, 0.0])[0]), -1.0)
        self.assertEqual(math.copysign(1, distinct([0.0, -0.0])[0]), 1.0)

    def test_the_first_object_itself_is_kept(self):
        a = "x" * 2000
        b = "".join(["x"] * 2000)
        self.assertIsNot(a, b)
        self.assertIs(distinct([a, b])[0], a)

    def test_one_nan_object_twice_is_one_element(self):
        nan = float("nan")
        result = distinct([nan, nan])
        self.assertEqual(len(result), 1)
        self.assertIs(result[0], nan)

    def test_two_nan_objects_both_stay(self):
        a, b = float("nan"), float("nan")
        result = distinct([a, b])
        self.assertEqual(len(result), 2)
        self.assertIs(result[0], a)
        self.assertIs(result[1], b)

    def test_decimal_nan_objects(self):
        a, b = decimal.Decimal("NaN"), decimal.Decimal("NaN")
        self.assertEqual(len(distinct([a, b])), 2)
        self.assertEqual(len(distinct([a, a])), 1)

    def test_different_types_never_equal(self):
        self.assertEqual(len(distinct(["a", b"a", ("a",), None, 0, False])), 5)

    def test_hashable_containers(self):
        self.assertEqual(distinct([(1, 2), (1, 2), frozenset({1}), frozenset({1})]), [(1, 2), frozenset({1})])

    def test_an_unhashable_element_is_typeerror(self):
        for values in ([[1], [1]], [1, {}], [1, 2, set()], [(1, [2])]):
            with self.subTest(values=values), self.assertRaises(TypeError):
                distinct(values)

    def test_an_unhashable_element_leaves_the_input_alone(self):
        values = [1, [2], 1]
        with self.assertRaises(TypeError):
            distinct(values)
        self.assertEqual(values, [1, [2], 1])

    def test_a_class_with_its_own_equality_and_hash(self):
        class Key:
            def __init__(self, k, tag):
                self.k, self.tag = k, tag

            def __eq__(self, other):
                return self.k == other.k

            def __hash__(self):
                return hash(self.k)

        a, b, c = Key(1, "a"), Key(1, "b"), Key(2, "c")
        self.assertEqual([x.tag for x in distinct([a, b, c])], ["a", "c"])

    def test_against_a_list_scan(self):
        generator = random.Random(1789)
        for _ in range(200):
            values = [generator.choice([1, 1.0, "a", b"a", None, (1,), 0, False, 2.5])
                      for _ in range(generator.randint(0, 30))]
            expected = []
            for value in values:
                if not any(value == seen for seen in expected):
                    expected.append(value)
            self.assertEqual(distinct(values), expected, values)

    def test_positional_only(self):
        with self.assertRaises(TypeError):
            distinct(values=[])


class GroupBy(unittest.TestCase):
    def test_empty_is_an_empty_dict(self):
        self.assertEqual(group_by([], len), {})
        self.assertIs(type(group_by([], len)), dict)
        self.assertEqual(group_by(iter(()), len), {})

    def test_a_plain_dict_not_a_defaultdict(self):
        result = group_by([1], lambda x: x)
        self.assertIs(type(result), dict)
        with self.assertRaises(KeyError):
            result[5]
        self.assertNotIn(5, result)

    def test_groups_in_first_seen_order(self):
        self.assertEqual(
            list(group_by(["b", "a", "c", "a", "b"], lambda x: x)),
            ["b", "a", "c"],
        )

    def test_first_seen_order_is_not_sorted_order(self):
        self.assertEqual(list(group_by([3, 1, 2, 3], lambda x: x)), [3, 1, 2])

    def test_within_a_group_the_input_order(self):
        result = group_by([5, 2, 9, 8, 1, 4], lambda x: x % 2)
        self.assertEqual(result, {1: [5, 9, 1], 0: [2, 8, 4]})

    def test_the_elements_themselves_not_copies(self):
        a, b = [1], [2]
        result = group_by([a, b], len)
        self.assertIs(result[1][0], a)
        self.assertIs(result[1][1], b)

    def test_unhashable_elements_are_fine(self):
        self.assertEqual(group_by([[1], [2, 3]], len), {1: [[1]], 2: [[2, 3]]})

    def test_an_unhashable_key_is_typeerror(self):
        with self.assertRaises(TypeError):
            group_by([1], lambda x: [x])

    def test_keys_equal_across_types_are_one_group_and_the_first_key_stays(self):
        result = group_by([1, 2, 3], lambda x: {1: 1, 2: 1.0, 3: True}[x])
        self.assertEqual(result, {1: [1, 2, 3]})
        self.assertIs(type(next(iter(result))), int)

    def test_none_is_a_key(self):
        self.assertEqual(group_by([1, 2], lambda x: None), {None: [1, 2]})

    def test_falsy_keys_are_keys(self):
        self.assertEqual(
            group_by([0, 1, 2], lambda x: {0: "", 1: 0, 2: False}[x]),
            {"": [0], 0: [1, 2]},
        )

    def test_nan_keys_by_object(self):
        a, b = float("nan"), float("nan")
        one_object = group_by([1, 2], lambda _: a)
        self.assertEqual(list(one_object.values()), [[1, 2]])
        two_objects = group_by([1, 2], lambda x: a if x == 1 else b)
        self.assertEqual(list(two_objects.values()), [[1], [2]])

    def test_any_iterable_once(self):
        self.assertEqual(group_by("aab", lambda c: c), {"a": ["a", "a"], "b": ["b"]})
        once = OnlyOnce([1, 2, 3])
        self.assertEqual(group_by(once, lambda x: x % 2), {1: [1, 3], 0: [2]})
        source = (x for x in range(4))
        self.assertEqual(group_by(source, lambda x: 0), {0: [0, 1, 2, 3]})
        self.assertEqual(list(source), [])

    def test_the_keys_order_and_count_of_calls(self):
        calls = []

        def key(x):
            calls.append(x)
            return x % 3

        group_by([4, 1, 7, 5], key)
        self.assertEqual(calls, [4, 1, 7, 5])

    def test_a_keys_error_propagates(self):
        with self.assertRaises(ZeroDivisionError):
            group_by([0], lambda x: 1 / x)

    def test_the_input_is_left_alone(self):
        values = [1, 2]
        group_by(values, lambda x: x)
        self.assertEqual(values, [1, 2])

    def test_against_a_list_scan(self):
        generator = random.Random(1867)
        for _ in range(100):
            values = [generator.randint(0, 9) for _ in range(generator.randint(0, 40))]
            keys = []
            for value in values:
                if value % 4 not in keys:
                    keys.append(value % 4)
            expected = {k: [v for v in values if v % 4 == k] for k in keys}
            got = group_by(values, lambda v: v % 4)
            self.assertEqual(got, expected)
            self.assertEqual(list(got), keys)

    def test_positional_only(self):
        with self.assertRaises(TypeError):
            group_by(values=[], key=len)


class ReduceMany(unittest.TestCase):
    def test_every_arity(self):
        values = [1, 2, 3, 4]
        for k in range(1, 40):
            folds = []
            expected = []
            for i in range(k):
                folds += [operator.add, i]
                expected.append(i + 10)
            with self.subTest(k=k):
                self.assertEqual(reduce_many(values, *folds), tuple(expected))

    def test_each_arity_of_the_overloads(self):
        self.assertEqual(reduce_many([1, 2], operator.add, 0, operator.mul, 1), (3, 2))
        self.assertEqual(reduce_many([1, 2], operator.add, 0, operator.mul, 1, max, 0), (3, 2, 2))
        self.assertEqual(reduce_many([1, 2], operator.add, 0, operator.mul, 1, max, 0, min, 9),
                         (3, 2, 2, 1))
        folds = [operator.add, 0, operator.mul, 1, max, 0, min, 9,
                 operator.sub, 0, operator.xor, 0, operator.or_, 0, lambda a, v: a + str(v), ""]
        answers = (3, 2, 2, 1, -3, 3, 3, "12")
        for k in range(5, 9):
            with self.subTest(k=k):
                self.assertEqual(reduce_many([1, 2], *folds[: 2 * k]), answers[:k])

    def test_empty_input_returns_the_seeds(self):
        seed = [1]
        result = reduce_many([], operator.add, 5, operator.add, "x", operator.add, seed)
        self.assertEqual(result, (5, "x", [1]))
        self.assertIs(result[2], seed)

    def test_a_seed_is_required_for_each_fold(self):
        with self.assertRaises(TypeError):
            reduce_many([1], operator.add)
        with self.assertRaises(TypeError):
            reduce_many([1], operator.add, 0, operator.mul)

    def test_alternating_arguments_not_pairs(self):
        with self.assertRaises(TypeError):
            reduce_many([1], (operator.add, 0))

    def test_the_result_is_a_tuple(self):
        self.assertIs(type(reduce_many([1], max, 0)), tuple)

    def test_heterogeneous_accumulators(self):
        result = reduce_many(
            [1, 2, 3],
            operator.add, 0,
            lambda a, v: a + str(v), "",
            lambda a, v: a + [v * 2], [],
            lambda a, v: {**a, v: v}, {},
            lambda a, v: a + (v,), (),
            lambda a, v: v, None,
            lambda a, v: a * v, fractions.Fraction(1, 2),
        )
        self.assertEqual(
            result,
            (6, "123", [2, 4, 6], {1: 1, 2: 2, 3: 3}, (1, 2, 3), 3, fractions.Fraction(3)),
        )

    def test_a_none_seed(self):
        self.assertEqual(reduce_many([1], lambda a, v: (a, v), None), ((None, 1),))

    def test_each_fold_sees_only_its_own_accumulator(self):
        result = reduce_many([1, 2], lambda a, v: a + [v], [], lambda a, v: a + [v * 10], [])
        self.assertEqual(result, ([1, 2], [10, 20]))

    def test_a_mutated_seed_is_the_callers(self):
        seen = []

        def op(a, v):
            a.append(v)
            return a

        seed = []
        result = reduce_many([1], op, seed)
        self.assertIs(result[0], seed)
        seen.append(seed)
        self.assertEqual(seen, [[1]])

    def test_left_fold_folds_in_argument_order_per_element(self):
        calls = []

        def fold(name):
            def op(acc, value):
                calls.append((name, acc, value))
                return acc + 1

            return op

        result = reduce_many(["x", "y"], fold("a"), 0, fold("b"), 10)
        self.assertEqual(
            calls,
            [("a", 0, "x"), ("b", 10, "x"), ("a", 1, "y"), ("b", 11, "y")],
        )
        self.assertEqual(result, (2, 12))

    def test_any_iterable_once(self):
        self.assertEqual(reduce_many("ab", operator.add, ""), ("ab",))
        once = OnlyOnce([1, 2, 3])
        self.assertEqual(reduce_many(once, operator.add, 0, max, 0), (6, 3))
        self.assertEqual(once.iterated, 1)

    def test_a_generator_is_walked_once_by_every_fold_together(self):
        source = (x for x in range(4))
        self.assertEqual(reduce_many(source, operator.add, 0, max, -1, min, 9), (6, 3, 0))
        self.assertEqual(list(source), [])

    def test_operations_may_be_any_callable(self):
        class Adder:
            def __call__(self, a, v):
                return a + v

        self.assertEqual(reduce_many([1, 2], Adder(), 0, max, 0, math.gcd, 0), (3, 2, 1))

    def test_an_operations_error_propagates(self):
        with self.assertRaises(ZeroDivisionError):
            reduce_many([0], lambda a, v: 1 / v, 0)

    def test_no_folds_is_an_empty_tuple(self):
        self.assertEqual(reduce_many([1, 2]), ())

    def test_the_input_is_left_alone(self):
        values = [1, 2, 3]
        reduce_many(values, operator.add, 0)
        self.assertEqual(values, [1, 2, 3])

    def test_positional_only(self):
        with self.assertRaises(TypeError):
            reduce_many(values=[], op=max, seed=0)


class UniqueBy(unittest.TestCase):
    def test_the_same_list_comes_back_shortened(self):
        values = ["one", "two", "three", "four", "six"]
        same = values
        result = unique_by(values, len)
        self.assertIs(result, values)
        self.assertIs(result, same)
        self.assertEqual(values, ["one", "three", "four", "six"])

    def test_adjacent_not_distinct(self):
        self.assertEqual(unique_by([1, 2, 1, 1, 2], lambda x: x), [1, 2, 1, 2])

    def test_the_first_of_each_run_survives(self):
        a, b, c, d = [1], [2], [3], [4, 4]
        self.assertEqual([id(x) for x in unique_by([a, b, c, d], len)], [id(a), id(d)])

    def test_empty(self):
        self.assertEqual(unique_by([], len), [])

    def test_the_key_is_called_once_per_element_in_order(self):
        calls = []

        def key(x):
            calls.append(x)
            return x // 2

        unique_by([1, 2, 3, 4, 5], key)
        self.assertEqual(calls, [1, 2, 3, 4, 5])

    def test_equal_keys_across_types_are_one_key(self):
        keys = {1: 1, 2: 1.0, 3: True, 4: decimal.Decimal(1)}
        self.assertEqual(unique_by([1, 2, 3, 4], keys.__getitem__), [1])

    def test_a_none_key_is_a_key(self):
        self.assertEqual(unique_by([1, 2, 3], lambda _: None), [1])

    def test_a_first_key_that_is_none_is_not_mistaken_for_no_key(self):
        keys = {1: None, 2: 0, 3: 0, 4: None}
        self.assertEqual(unique_by([1, 2, 3, 4], keys.__getitem__), [1, 2, 4])

    def test_unhashable_keys_need_only_equality(self):
        self.assertEqual(unique_by([1, 2, 3], lambda x: [x // 2]), [1, 2])

    def test_a_key_with_no_hash_at_all(self):
        class NoHash:
            __hash__ = None

            def __init__(self, k):
                self.k = k

            def __eq__(self, other):
                return self.k == other.k

        self.assertEqual(unique_by([1, 1, 2], NoHash), [1, 2])

    def test_a_nan_key_is_never_equal_to_the_last(self):
        nan = float("nan")
        self.assertEqual(unique_by([1, 2], lambda _: nan), [1, 2])
        self.assertEqual(unique_by([1, 2], lambda _: float("nan")), [1, 2])

    def test_on_a_list_subclass_the_same_object_comes_back(self):
        class MyList(list):
            pass

        values = MyList([1, 1, 2])
        result = unique_by(values, lambda x: x)
        self.assertIs(result, values)
        self.assertEqual(values, [1, 2])

    def test_a_keys_error_propagates(self):
        with self.assertRaises(ZeroDivisionError):
            unique_by([0], lambda x: 1 / x)

    def test_against_a_scan(self):
        generator = random.Random(1945)
        for _ in range(300):
            values = [generator.randint(0, 3) for _ in range(generator.randint(0, 30))]
            expected = [v for i, v in enumerate(values) if i == 0 or values[i - 1] != v]
            self.assertEqual(unique_by(list(values), lambda x: x), expected, values)

    def test_positional_only(self):
        with self.assertRaises(TypeError):
            unique_by(values=[], key=len)


def check_nth(test, original, k):
    """Against the sorted reference: the value at k, the two sides, nothing lost."""
    values = list(original)
    expected = sorted(original)[k]
    result = nth_element(values, k)
    test.assertEqual(result, expected, (original, k))
    test.assertEqual(values[k], expected, (original, k))
    test.assertTrue(all(not (expected < x) for x in values[:k]), (original, k))
    test.assertTrue(all(not (x < expected) for x in values[k + 1:]), (original, k))
    test.assertEqual(collections.Counter(values), collections.Counter(original), (original, k))


class NthElement(unittest.TestCase):
    def test_every_type_with_an_ordering(self):
        cases = [
            ["pear", "fig", "kiwi", "apple"],
            [1.5, -2.5, 0.0, 9.0],
            [(1, "b"), (1, "a"), (0, "z")],
            [fractions.Fraction(1, 3), 0.25, 0.5, 1],
            [b"b", b"a", b"c"],
            [True, False, True],
        ]
        for values in cases:
            for k in range(len(values)):
                check_nth(self, values, k)

    def test_the_element_itself_is_returned(self):
        a, b, c = (2, "a"), (1, "b"), (3, "c")
        values = [a, b, c]
        self.assertIs(nth_element(values, 1), a)
        self.assertIs(values[1], a)

    def test_it_rearranges_the_callers_list(self):
        values = [3, 1, 2]
        same = values
        nth_element(values, 0)
        self.assertIs(values, same)
        self.assertEqual(values[0], 1)
        self.assertEqual(sorted(values), [1, 2, 3])

    def test_it_is_not_a_full_sort_on_a_case_where_a_sort_would_differ(self):
        # The doc promises only the partition, so only the partition is checked.
        values = list(range(100, 0, -1))
        check_nth(self, values, 50)

    def test_only_less_than_is_asked(self):
        class OnlyLt:
            def __init__(self, x):
                self.x = x

            def __lt__(self, other):
                return self.x < other.x

            def __gt__(self, other):
                raise AssertionError("> was asked")

            def __le__(self, other):
                raise AssertionError("<= was asked")

            def __ge__(self, other):
                raise AssertionError(">= was asked")

            def __eq__(self, other):
                raise AssertionError("== was asked")

            __hash__ = None

        values = [OnlyLt(v) for v in [5, 2, 8, 1, 9, 3]]
        result = nth_element(values, 2)
        self.assertEqual(result.x, 3)

    def test_out_of_range_is_indexerror(self):
        for values, k in (([1, 2, 3], 3), ([1, 2, 3], 99), ([1, 2, 3], -1), ([1, 2, 3], -3), ([], 0), ([], -1)):
            with self.subTest(values=values, k=k), self.assertRaises(IndexError):
                nth_element(values, k)

    def test_an_error_leaves_the_list_untouched(self):
        values = [3, 1, 2]
        with self.assertRaises(IndexError):
            nth_element(values, 7)
        self.assertEqual(values, [3, 1, 2])

    def test_k_must_be_an_integer(self):
        for k in (1.0, "1", None, [1]):
            with self.subTest(k=k), self.assertRaises(TypeError):
                nth_element([1, 2], k)

    def test_k_may_be_anything_with_index(self):
        class Two:
            def __index__(self):
                return 2

        self.assertEqual(nth_element([3, 1, 2], Two()), 3)

    def test_a_single_element_needs_no_comparison(self):
        class NoCompare:
            def __lt__(self, other):
                raise AssertionError("compared")

        element = NoCompare()
        self.assertIs(nth_element([element], 0), element)

    def test_nan_is_unspecified_but_ends_and_loses_nothing(self):
        nan = float("nan")
        for pattern in ([nan, 1.0, 2.0], [1.0, nan, 2.0, nan], [nan] * 5, [3.0, nan, 1.0, 2.0, nan, 0.0, 9.0]):
            for k in range(len(pattern)):
                values = list(pattern)
                result = nth_element(values, k)
                self.assertIs(result, values[k])
                self.assertEqual(
                    sorted(repr(x) for x in values),
                    sorted(repr(x) for x in pattern),
                )

    def test_a_nonsense_ordering_ends_and_loses_nothing(self):
        class Always:
            def __init__(self, x):
                self.x = x

            def __lt__(self, other):
                return True

        class Never:
            def __init__(self, x):
                self.x = x

            def __lt__(self, other):
                return False

        for cls in (Always, Never):
            for n in range(1, 40):
                values = [cls(i) for i in range(n)]
                ids = sorted(id(x) for x in values)
                nth_element(values, n // 2)
                self.assertEqual(sorted(id(x) for x in values), ids)

    def test_a_list_subclass(self):
        class MyList(list):
            pass

        values = MyList([3, 1, 2])
        self.assertEqual(nth_element(values, 2), 3)

    def test_random_against_a_sort(self):
        generator = random.Random(1492)
        for _ in range(200):
            values = [generator.randint(-20, 20) for _ in range(generator.randint(1, 80))]
            check_nth(self, values, generator.randrange(len(values)))

    def test_positional_only(self):
        with self.assertRaises(TypeError):
            nth_element(values=[1], k=0)


class HoldsNothingBack(unittest.TestCase):
    """`extra space` for what takes a generator: nothing piles up while it walks."""

    def source(self, n):
        for i in range(n):
            yield Live(i)

    def test_count_if_does_not_gather_the_input(self):
        Live.reset()
        count_if(self.source(2000), lambda x: True)
        self.assertLessEqual(Live.peak, 3)

    def test_reduce_many_does_not_gather_the_input(self):
        Live.reset()
        reduce_many(self.source(2000), lambda a, v: a + 1, 0, lambda a, v: a + 1, 0)
        self.assertLessEqual(Live.peak, 3)




if __name__ == "__main__":
    unittest.main()
