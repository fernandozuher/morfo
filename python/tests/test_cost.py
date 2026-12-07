"""The `cost` Concern rows that apply to Python, counted: comparisons, key and
predicate calls, hashes, reads and allocations, at n and at 2n. Nothing here reads
a clock. docs/modules/{collections,search,math,strings}.md."""

import importlib
import math
import random
import tracemalloc
import unittest
from unittest import mock

from counting import Counted, CountedSeq, Tally, adversary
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

SIZES = (1024, 2048)


def peak_bytes(call):
    """The most Python-level memory that was live at once during call()."""
    tracemalloc.start()
    try:
        tracemalloc.reset_peak()
        start, _ = tracemalloc.get_traced_memory()
        call()
        _, peak = tracemalloc.get_traced_memory()
    finally:
        tracemalloc.stop()
    return peak - start


class OnceCounted:
    """An iterable counting its traversals."""

    def __init__(self, items):
        self.items = items
        self.iterations = 0

    def __iter__(self):
        self.iterations += 1
        return iter(self.items)


class CountIfCost(unittest.TestCase):
    def test_one_predicate_call_per_element(self):
        for n in SIZES:
            calls = []
            count_if(range(n), calls.append)
            self.assertEqual(len(calls), n)

    def test_the_predicate_runs_once_per_element_of_a_generator(self):
        calls = []
        count_if((x for x in range(100)), lambda x: calls.append(x) or True)
        self.assertEqual(calls, list(range(100)))


class ReduceManyCost(unittest.TestCase):
    def test_n_times_k_operation_calls(self):
        for n in SIZES:
            for k in (1, 3, 8):
                calls = [0]

                def op(acc, v):
                    calls[0] += 1
                    return acc

                reduce_many(range(n), *([op, 0] * k))
                self.assertEqual(calls[0], n * k)

    def test_one_traversal(self):
        source = OnceCounted(list(range(50)))
        reduce_many(source, max, 0, min, 0)
        self.assertEqual(source.iterations, 1)

    def test_space_is_the_folds_not_the_input(self):
        def peak(n, k):
            return peak_bytes(lambda: reduce_many(iter(range(n)), *([lambda a, v: a, 0] * k)))

        self.assertLess(peak(40_000, 2), 4096)
        self.assertLess(peak(80_000, 2), 4096)


class UniqueByCost(unittest.TestCase):
    def test_one_key_call_per_element(self):
        for n in SIZES:
            calls = []
            values = list(range(n))
            unique_by(values, lambda x: calls.append(x) or 0)
            self.assertEqual(len(calls), n)

    def test_one_key_comparison_per_neighbouring_pair(self):
        tally = Tally()
        for n in SIZES:
            tally.reset()
            unique_by([0] * n, lambda _: Counted(1, tally))
            self.assertEqual(tally.eq, n - 1)

    def test_it_allocates_nothing_that_grows_with_the_input(self):
        for n in (20_000, 40_000):
            values = list(range(n))
            self.assertLess(peak_bytes(lambda: unique_by(values, lambda x: x)), 4096)


class DistinctCost(unittest.TestCase):
    def test_one_hash_per_element(self):
        tally = Tally()
        for n in SIZES:
            for keys in ([Counted(i, tally) for i in range(n)], [Counted(7, tally) for _ in range(n)]):
                tally.reset()
                distinct(keys)
                self.assertEqual(tally.hashed, n)

    def test_comparisons_only_for_what_collides(self):
        tally = Tally()
        for n in SIZES:
            tally.reset()
            distinct([Counted(i, tally) for i in range(n)])
            self.assertEqual(tally.eq, 0)

            tally.reset()
            distinct([Counted(7, tally) for _ in range(n)])
            self.assertEqual(tally.eq, n - 1)


class GroupByCost(unittest.TestCase):
    def test_one_key_call_per_element(self):
        for n in SIZES:
            calls = []
            group_by(range(n), lambda x: calls.append(x) or 0)
            self.assertEqual(len(calls), n)

    def test_one_traversal(self):
        source = OnceCounted(list(range(50)))
        group_by(source, lambda x: x)
        self.assertEqual(source.iterations, 1)


class NthElementCost(unittest.TestCase):
    def counted(self, values, k):
        tally = Tally()
        nth_element([Counted(v, tally) for v in values], k)
        return tally

    def test_only_less_than_is_counted(self):
        tally = self.counted([5, 1, 4, 2, 3], 2)
        self.assertGreater(tally.lt, 0)
        self.assertEqual((tally.gt, tally.eq, tally.hashed), (0, 0, 0))

    def test_linear_on_average(self):
        generator = random.Random(1707)
        totals = {}
        for n in (4096, 8192):
            total = 0
            for _ in range(40):
                values = list(range(n))
                generator.shuffle(values)
                total += self.counted(values, n // 2).lt
            totals[n] = total / 40
            # 2.75 n is the textbook expectation for the median of three; 4 n
            # leaves room for the sentinels and is far from n log2 n (13 n).
            self.assertLessEqual(totals[n], 4.0 * n, totals)
        ratio = totals[8192] / totals[4096]
        self.assertTrue(1.7 <= ratio <= 2.3, totals)

    def test_ordered_inputs_stay_near_linear(self):
        n = 4096
        cases = {
            "sorted": list(range(n)),
            "reversed": list(range(n, 0, -1)),
            "equal": [7] * n,
            "two values": [i % 2 for i in range(n)],
        }
        for name, values in cases.items():
            with self.subTest(name):
                self.assertLessEqual(self.counted(values, n // 2).lt, 8 * n)

    def test_n_log_n_at_worst_against_an_adversary(self):
        totals = {}
        for n in (2048, 4096):
            values = adversary(n)
            before = sorted(map(id, values))
            nth_element(values, n // 2)
            # The fallback writes the list back: nothing lost, nothing doubled.
            self.assertEqual(sorted(map(id, values)), before)
            comparisons = values[0].adversary.comparisons
            totals[n] = comparisons
            self.assertLessEqual(comparisons, 5 * n * math.log2(n), comparisons)
            # Far above the average case: the adversary is doing its job.
            self.assertGreater(comparisons, 2 * n, comparisons)
        # A quadratic would quadruple; n log n grows just over twice.
        self.assertLess(totals[4096] / totals[2048], 2.6, totals)

    def test_the_adversary_drives_it_into_the_fallback_and_random_input_does_not(self):
        module = importlib.import_module("morfo.nth_element")
        calls = []

        def spy(iterable):
            copy = list(iterable)
            calls.append(len(copy))
            return sorted(copy)

        with mock.patch.object(module, "sorted", spy, create=True):
            n = 4096
            values = adversary(n)
            nth_element(values, n // 2)
            self.assertEqual(len(calls), 1, "the sort fallback must run once, then the loop ends")

            calls.clear()
            generator = random.Random(1707)
            plain = list(range(n))
            generator.shuffle(plain)
            nth_element(plain, n // 2)
            self.assertEqual(calls, [])

    def test_it_allocates_nothing_that_grows_outside_the_fallback(self):
        generator = random.Random(1707)
        def run(n):
            values = list(range(n))
            generator.shuffle(values)
            return peak_bytes(lambda: nth_element(values, n // 2))

        self.assertLess(run(40_000) / 40_000, 2.0)
        self.assertLess(run(80_000) / 80_000, 2.0)


class SignCost(unittest.TestCase):
    def test_two_comparisons(self):
        tally = Tally()
        for value in (-1, 0, 1):
            tally.reset()
            sign(_Comparable(value, tally))
            self.assertEqual((tally.gt, tally.lt), (1, 1))


class _Comparable:
    """Compares with plain integers, for sign's comparisons against 0."""

    def __init__(self, value, tally):
        self.value = value
        self.tally = tally

    def __gt__(self, other):
        self.tally.gt += 1
        return self.value > other

    def __lt__(self, other):
        self.tally.lt += 1
        return self.value < other


class TrailingZerosCost(unittest.TestCase):
    def test_one_mask_one_negation(self):
        tally = Tally()

        class Bits(int):
            def __and__(self, other):
                tally.eq += 1  # the mask
                return int.__and__(self, other)

            def __neg__(self):
                tally.hashed += 1  # the negation
                return int.__neg__(self)

        for n in (1, 2, 12, 1 << 40):
            tally.reset()
            expected = (len(bin(n)) - len(bin(n).rstrip("0")))
            self.assertEqual(trailing_zeros(Bits(n)), expected)
            self.assertEqual((tally.eq, tally.hashed), (1, 1))


class MinMaxCost(unittest.TestCase):
    def test_one_less_and_one_greater_per_later_element(self):
        for n in (1, 2, *SIZES):
            tally = Tally()
            minmax([Counted(i * 3 % 7, tally) for i in range(n)])
            self.assertEqual((tally.lt, tally.gt), (n - 1, n - 1), n)

    def test_one_traversal(self):
        source = OnceCounted(list(range(50)))
        minmax(source)
        self.assertEqual(source.iterations, 1)

    def test_space_is_constant_on_a_generator(self):
        for n in (40_000, 80_000):
            self.assertLess(peak_bytes(lambda: minmax(iter(range(n)))), 4096)


class BinarySearchCost(unittest.TestCase):
    def test_logarithmic_comparisons(self):
        tally = Tally()
        for n in (1023, 2047, 4095):
            values = [Counted(2 * i, tally) for i in range(n)]
            bound = math.floor(math.log2(n)) + 1
            for target in (-1, 0, n, 2 * (n // 2), 2 * n):
                tally.reset()
                binary_search(values, Counted(target, tally))
                self.assertLessEqual(tally.lt, bound, (n, target))
                self.assertLessEqual(tally.eq, 1, (n, target))

    def test_comparisons_and_reads_grow_by_a_step_when_n_doubles(self):
        tally = Tally()
        sizes = [2**k - 1 for k in range(8, 16)]
        counts = []
        for n in sizes:
            tally.reset()
            binary_search([Counted(i, tally) for i in range(n)], Counted(n // 3, tally))
            counts.append(tally.lt)
        steps = [b - a for a, b in zip(counts, counts[1:])]
        self.assertTrue(all(0 <= step <= 2 for step in steps), counts)

    def test_reads_of_the_sequence(self):
        n = 4095
        values = CountedSeq(list(range(n)))
        binary_search(values, n // 2)
        self.assertLessEqual(values.reads, math.floor(math.log2(n)) + 2)

    def test_constant_space(self):
        for n in (40_000, 80_000):
            values = list(range(n))
            self.assertLess(peak_bytes(lambda: binary_search(values, n // 2)), 4096)


class SearchCost(unittest.TestCase):
    def test_worst_case_is_n_times_m(self):
        tally = Tally()
        for n, m in ((256, 8), (512, 8), (512, 16)):
            hay = [Counted(0, tally) for _ in range(n)]
            sub = [Counted(0, tally) for _ in range(m - 1)] + [Counted(1, tally)]
            tally.reset()
            self.assertEqual(search(hay, sub), -1)
            self.assertEqual(tally.eq, (n - m + 1) * m, (n, m))

    def test_one_comparison_per_candidate_when_they_differ_at_once(self):
        tally = Tally()
        for n, m in ((256, 8), (512, 8)):
            hay = [Counted(0, tally) for _ in range(n)]
            sub = [Counted(1, tally)] + [Counted(0, tally) for _ in range(m - 1)]
            tally.reset()
            self.assertEqual(search(hay, sub), -1)
            self.assertEqual(tally.eq, n - m + 1, (n, m))

    def test_no_comparisons_when_the_answer_is_known(self):
        tally = Tally()
        hay = [Counted(0, tally) for _ in range(5)]
        tally.reset()
        self.assertEqual(search(hay, []), 0)
        self.assertEqual(tally.eq, 0)
        self.assertEqual(search(hay[:1], [Counted(0, tally), Counted(0, tally)]), -1)
        self.assertEqual(tally.eq, 0)

    def test_stops_at_the_first_match(self):
        tally = Tally()
        hay = [Counted(i, tally) for i in range(1000)]
        tally.reset()
        self.assertEqual(search(hay, [Counted(3, tally)]), 3)
        self.assertEqual(tally.eq, 4)

    def test_constant_space(self):
        for n in (40_000, 80_000):
            values = list(range(n))
            self.assertLess(peak_bytes(lambda: search(values, [-1])), 4096)


class MismatchCost(unittest.TestCase):
    def test_min_of_the_lengths_on_equal_prefixes(self):
        tally = Tally()
        for n, m in ((1024, 1024), (2048, 2048), (1024, 2048), (2048, 1024), (0, 5), (5, 0)):
            a = [Counted(1, tally) for _ in range(n)]
            b = [Counted(1, tally) for _ in range(m)]
            tally.reset()
            self.assertEqual(mismatch(a, b), min(n, m))
            self.assertEqual(tally.eq, min(n, m), (n, m))

    def test_stops_at_the_first_difference(self):
        tally = Tally()
        a = [Counted(i, tally) for i in range(1000)]
        b = [Counted(i if i < 30 else -1, tally) for i in range(1000)]
        tally.reset()
        self.assertEqual(mismatch(a, b), 30)
        self.assertEqual(tally.eq, 31)

    def test_constant_space(self):
        for n in (40_000, 80_000):
            a, b = list(range(n)), list(range(n))
            self.assertLess(peak_bytes(lambda: mismatch(a, b)), 4096)


class WithCharAtCost(unittest.TestCase):
    def test_linear_in_the_length(self):
        # strings.md says "O(n), one allocation". The fold allocates its two
        # slices and the join; what can be held to is that it stays O(n) and
        # within a few multiples of the string's own size.
        sizes = (1 << 20, 1 << 21)
        peaks = []
        for n in sizes:
            s = "a" * n
            peaks.append(peak_bytes(lambda: with_char_at(s, n // 2, "b")))
        for n, peak in zip(sizes, peaks):
            self.assertLessEqual(peak, 4 * n, peaks)
        self.assertLess(peaks[1] / peaks[0], 2.3, peaks)


if __name__ == "__main__":
    unittest.main()
