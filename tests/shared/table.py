"""
The cases of the shared table.

The rows written by hand come from the Concern rows of docs/modules/*.md, one or
more per row that a shared case can reach. The exhaustive and random rows are
computed by reference.py. Every hand-written row whose function has a reference
is checked against it when the table is built, so a typo in a row stops the
generator instead of becoming a false failure in ten ports.

The values stay inside what every port's element type can hold (32 bits, signed):
overflow and each type's own boundaries are per-port and live in each port's own
tests.
"""

from __future__ import annotations

import itertools
import math
import random

import ops  # noqa: F401  (registers the operations)
import reference as ref
from model import REGISTRY, Error, Row, cases

SEED = 20261109
A = (0, 1, 2)
INT_MAX = 2**31 - 1
INT_MIN = -(2**31)
RAISES = ("cpp", "cs", "java", "go", "rs", "js", "ts", "py", "rb")


def arrays(maxlen=6, alphabet=A):
    for n in range(maxlen + 1):
        yield from (list(t) for t in itertools.product(alphabet, repeat=n))


def sorted_arrays(maxlen=6, alphabet=A):
    return (a for a in arrays(maxlen, alphabet) if a == sorted(a))


def rand_arrays(rng, count, maxlen, lo=-50, hi=50):
    for _ in range(count):
        yield [rng.randint(lo, hi) for _ in range(rng.randint(0, maxlen))]


def exhaust(name, domain, fn=None, only=None):
    target = REGISTRY[name]
    fn = fn or target.reference
    for args in domain:
        args = args if isinstance(args, tuple) else (args,)
        try:
            expected = fn(*args)
        except (IndexError, ValueError):
            expected = Error
        target.rows.append(Row(args, expected, "exhaustive", frozenset(only) if only else None))


def randoms(name, domain, fn=None, only=None):
    target = REGISTRY[name]
    fn = fn or target.reference
    for args in domain:
        args = args if isinstance(args, tuple) else (args,)
        target.rows.append(Row(args, fn(*args), "random", frozenset(only) if only else None))


rng = random.Random(SEED)

# --- collections --------------------------------------------------------------

REGISTRY["counter"].reference = ref.counter
cases("counter",
      ([], {}, "C was deferred and is now shipped"),
      ([5], {5: 1}, "C was deferred and is now shipped"),
      ([3, 1, 3], {1: 1, 3: 2}, "C was deferred and is now shipped"))
exhaust("counter", arrays(5))
randoms("counter", rand_arrays(rng, 30, 40))

REGISTRY["count"].reference = ref.count
cases("count",
      (([], 3), 0, "empty input"),
      (([3, 1, 3], 3), 2, "equality"),
      (([1, 2], 3), 0, "equality"))
exhaust("count", ((a, x) for a in arrays(5) for x in A))
randoms("count", ((a, 0) for a in rand_arrays(rng, 20, 40, -2, 2)))

REGISTRY["count_if"].reference = ref.count_if
cases("count_if", ([], 0, "empty input"), ([2, 4, 5], 2, "extra space"))
exhaust("count_if", arrays(5))
randoms("count_if", rand_arrays(rng, 20, 40))

REGISTRY["sort"].reference = ref.sort
cases("sort",
      ([], [], "JavaScript is admitted for a silent wrong answer"),
      ([2, 10, 1], [1, 2, 10], "JavaScript is admitted for a silent wrong answer"),
      ([3, -1, 2, -7], [-7, -1, 2, 3], "C is admitted for ceremony plus a trap"))
exhaust("sort", arrays(5))
randoms("sort", rand_arrays(rng, 30, 64))

REGISTRY["unique"].reference = ref.unique
cases("unique",
      ([], [], "C++ is admitted for its own most infamous idiom"),
      ([1, 1, 2, 1, 1], [1, 2, 1], "C++ is admitted for its own most infamous idiom"))
exhaust("unique", arrays(5))

REGISTRY["unique_by"].reference = ref.unique_by
cases("unique_by",
      ([], [], "which survives"),
      ([1, 4, 7, 2], [1, 2], "which survives"),
      ([1, 2, 4, 1], [1, 2, 4], "adjacent, not distinct"))
exhaust("unique_by", arrays(5, (0, 1, 2, 3)))

REGISTRY["reduce_many"].reference = ref.reduce_many
cases("reduce_many",
      ([], [0, -1000000], "seed"),
      ([1, 2, 3], [6, 3], "evaluation order"))
exhaust("reduce_many", arrays(5))
randoms("reduce_many", rand_arrays(rng, 20, 40))

REGISTRY["at"].reference = ref.at
AT_FAILS = ("cpp", "java", "go", "rs")
cases("at",
      (([5, 6, 7], 0), 5, "index type"),
      (([5, 6, 7], 2), 7, "index type"),
      (([5, 6, 7], -1), 7, "index type"),
      (([5, 6, 7], -3), 5, "index type"),
      (([5, 6, 7], 3), Error, "out of range", AT_FAILS),
      (([5, 6, 7], -4), Error, "out of range", AT_FAILS),
      (([], 0), Error, "empty input", AT_FAILS),
      (([], -1), Error, "empty input", AT_FAILS))

REGISTRY["is_sorted"].reference = ref.is_sorted
cases("is_sorted",
      ([], True, "empty or one element"),
      ([5], True, "empty or one element"),
      ([1, 1, 2], True, "ordering"),
      ([2, 1], False, "early exit"))
exhaust("is_sorted", arrays(6))
randoms("is_sorted", (sorted(a) for a in rand_arrays(rng, 20, 40)))

REGISTRY["is_sorted_by"].reference = ref.is_sorted_desc
cases("is_sorted_by",
      ([], True, "empty or one element"),
      ([5], True, "empty or one element"),
      ([3, 2, 2, 1], True, "ordering"),
      ([1, 2], False, "ordering"))
exhaust("is_sorted_by", arrays(5))

REGISTRY["transform"].reference = ref.transform
cases("transform",
      ([], [], "empty input"),
      ([1, 2], [2, 3], "return value"))
exhaust("transform", arrays(4))

REGISTRY["partition"].reference = ref.partition
cases("partition",
      ([], [[], []], "empty input"),
      ([1, 2, 3, 4], [[2, 4], [1, 3]], "stability"),
      ([2, 4], [[2, 4], []], "stability"),
      ([1, 3], [[], [1, 3]], "stability"))
exhaust("partition", arrays(6))
randoms("partition", rand_arrays(rng, 30, 64))

REGISTRY["take_while"].reference = ref.take_while
REGISTRY["drop_while"].reference = ref.drop_while
for name, rows in (("take_while", [[], [2], [2, 4]]), ("drop_while", [[], [1], [3, 4]])):
    cases(name,
          ([], [], "empty input"),
          ([2, 1], rows[1], "the predicate"),
          ([2, 4, 3, 4], rows[2], "the predicate"))
    exhaust(name, arrays(6))

REGISTRY["rotate"].reference = ref.rotate
cases("rotate",
      (([1, 2, 3, 4], 1), [2, 3, 4, 1], "direction"),
      (([1, 2, 3, 4], -1), [4, 1, 2, 3], "direction"),
      (([1, 2, 3, 4], 9), [2, 3, 4, 1], "k out of range"),
      (([1, 2, 3, 4], -9), [4, 1, 2, 3], "k out of range"),
      (([], 3), [], "empty input"))
exhaust("rotate", ((a, k) for a in arrays(4) for k in range(-6, 7)))

REGISTRY["chunk"].reference = ref.chunk
REGISTRY["windows"].reference = ref.windows
WINDOW_FAILS = ("cs", "go", "js", "ts")
cases("chunk",
      (([1, 2], 0), Error, "n < 1", ("js", "ts")),
      (([1, 2], -1), Error, "n < 1", ("js", "ts")),
      (([1, 2], 5), [[1, 2]], "n greater than the length"),
      (([], 3), [], "empty input"),
      (([1, 2, 3], 2), [[1, 2], [3]], "overlap"))
cases("windows",
      (([1, 2], 0), Error, "n < 1", WINDOW_FAILS),
      (([1, 2], -1), Error, "n < 1", WINDOW_FAILS),
      (([1, 2], 5), [], "n greater than the length"),
      (([], 3), [], "empty input"),
      (([1, 2, 3], 2), [[1, 2], [2, 3]], "overlap"))
exhaust("chunk", ((a, n) for a in arrays(5) for n in range(1, 7)))
exhaust("windows", ((a, n) for a in arrays(5) for n in range(1, 7)))

REGISTRY["shuffle_sorted"].reference = ref.sort
cases("shuffle_sorted",
      ([], [], "distribution"),
      ([3, 1, 2], [1, 2, 3], "distribution"))
exhaust("shuffle_sorted", arrays(4))

REGISTRY["sample_sorted"].reference = lambda a, k: sorted(a)[:k]
SAMPLE_FAILS = ("cs", "java", "js", "ts")
cases("sample_sorted",
      (([1, 2, 3], 0), [], "k out of range"),
      (([3, 1, 2], 3), [1, 2, 3], "k out of range"),
      (([1, 2], 3), Error, "k out of range", SAMPLE_FAILS),
      (([1, 2], -1), Error, "k out of range", SAMPLE_FAILS))
exhaust("sample_sorted", ((a, len(a)) for a in arrays(4)))

cases("get_or",
      (([1, 2], [10, 0], 2, 7), 0, "a stored falsy value"),
      (([1, 2], [10, 20], 1, 7), 10, "cost"),
      (([1, 2], [10, 20], 3, 7), 7, "missing key"),
      (([], [], 1, 7), 7, "missing key"))

REGISTRY["distinct"].reference = ref.distinct
cases("distinct",
      ([], [], "empty input"),
      ([1, 2, 1, 1, 3], [1, 2, 3], "which copy is kept"))
exhaust("distinct", arrays(5))
randoms("distinct", rand_arrays(rng, 30, 64, -5, 5))

REGISTRY["group_by"].reference = ref.group_by
cases("group_by",
      ([], {}, "empty input"),
      ([1, 4, 2], {1: [1, 4], 2: [2]}, "order within a group"))
exhaust("group_by", arrays(5, (0, 1, 2, 3)))
randoms("group_by", rand_arrays(rng, 30, 40))

REGISTRY["nth_element"].reference = ref.nth_element
NTH_FAILS = ("go", "java", "py", "js", "ts", "rb")
cases("nth_element",
      (([5], 0), 5, "k"),
      (([3, 1, 2], 1), 2, "ordering"),
      (([10, 9, 100], 2), 100, "ordering"),
      (([3, 1], 2), Error, "k", NTH_FAILS),
      (([3, 1], -1), Error, "k", NTH_FAILS),
      (([], 0), Error, "k", NTH_FAILS))
exhaust("nth_element", ((a, k) for a in arrays(5) for k in range(len(a))))
randoms("nth_element", ((a, rng.randrange(len(a))) for a in rand_arrays(rng, 40, 64) if a))

REGISTRY["merge"].reference = ref.merge
cases("merge",
      (([], []), [], "the inputs"),
      (([1], []), [1], "the inputs"),
      (([], [1]), [1], "the inputs"),
      (([1, 3], [1, 2]), [1, 1, 2, 3], "ties"))
SORTED4 = list(sorted_arrays(4))
exhaust("merge", ((a, b) for a in SORTED4 for b in SORTED4))
randoms("merge", ((sorted(a), sorted(b)) for a, b in zip(rand_arrays(rng, 30, 40), rand_arrays(rng, 30, 40))))

REGISTRY["smallest"].reference = ref.smallest
REGISTRY["largest"].reference = ref.largest
K_FAILS = ("go", "java", "js", "ts")
for name, big in (("smallest", [1, 2, 3]), ("largest", [3, 2, 1])):
    cases(name,
          (([3, 1, 2], 0), [], "k"),
          (([3, 1, 2], 3), big, "order of the result"),
          (([3, 1, 2], 9), big, "k"),
          (([3, 1], -1), Error, "k", K_FAILS))
    exhaust(name, ((a, k) for a in arrays(5) for k in range(len(a) + 2)))
    randoms(name, ((a, rng.randint(0, len(a) + 1)) for a in rand_arrays(rng, 30, 64)))

REGISTRY["chunk_by"].reference = ref.chunk_by
cases("chunk_by",
      ([], [], "empty input"),
      ([1, 3, 2, 4, 5], [[1, 3], [2, 4], [5]], "order"))
exhaust("chunk_by", arrays(6))

REGISTRY["zip_longest"].reference = ref.zip_longest
cases("zip_longest",
      (([], [], 9), [], "both empty"),
      (([1, 2], [3], 9), [[1, 3], [2, 9]], "length"),
      (([1], [3, 4], 9), [[1, 3], [9, 4]], "length"))
exhaust("zip_longest", ((a, b, 9) for a in arrays(3) for b in arrays(3)))

cases("choice_single",
      ([7], 7, "distribution"),
      ([], Error, "empty input", ("js", "ts")))

# --- search -------------------------------------------------------------------

REGISTRY["lower_bound"].reference = ref.lower_bound
REGISTRY["upper_bound"].reference = ref.upper_bound
for name, equal in (("lower_bound", 1), ("upper_bound", 3)):
    cases(name,
          (([], 3), 0, "empty input"),
          (([1, 2], 9), 2, "value above every element"),
          (([1, 2, 2, 3], 2), equal, "comparison"))
    exhaust(name, ((a, x) for a in sorted_arrays(6) for x in range(-1, 4)))
    randoms(name, ((sorted(a), rng.randint(-55, 55)) for a in rand_arrays(rng, 40, 64)))

REGISTRY["binary_search"].reference = ref.binary_search
cases("binary_search",
      (([], 3), False, "empty input"),
      (([1, 3], 3), True, "comparison"),
      (([1, 3], 2), False, "comparison"),
      (([1, 3], 9), False, "comparison"))
exhaust("binary_search", ((a, x) for a in sorted_arrays(6) for x in range(-1, 4)))
randoms("binary_search", ((sorted(a), rng.randint(-55, 55)) for a in rand_arrays(rng, 40, 64)))

REGISTRY["search"].reference = ref.search
cases("search",
      (([1, 2], []), 0, "empty sub"),
      (([], []), 0, "empty sub"),
      (([1], [1, 2]), -1, "sub longer than values"),
      (([1, 2, 1, 2], [2, 1]), 1, "equality"),
      (([1, 2], [3]), -1, "equality"))
ARR3 = list(arrays(3))
exhaust("search", ((a, b) for a in arrays(4) for b in ARR3))

REGISTRY["mismatch"].reference = ref.mismatch
cases("mismatch",
      (([1, 2], [1, 2]), 2, "equal sequences"),
      (([], [1]), 0, "either empty"),
      (([1], []), 0, "either empty"),
      (([1, 2], [1, 3]), 1, "result"),
      (([1], [1, 2]), 1, "result"))
exhaust("mismatch", ((a, b) for a in arrays(3) for b in arrays(3)))

# --- combinatorics ------------------------------------------------------------

REGISTRY["combinations"].reference = ref.combinations
REGISTRY["permutations"].reference = ref.permutations
RS = ("cpp", "cs", "java", "go", "js", "ts")
for name in ("combinations", "permutations"):
    cases(name,
          (([1, 2], -1), Error, "r out of range", RS),
          (([1, 2], 3), [], "r out of range"),
          (([1, 2], 0), [[]], "r == 0"),
          (([], 0), [[]], "r == 0"),
          (([1, 1], 1), [[1], [1]], "duplicates"))
    exhaust(name, ((a, r) for a in arrays(4) for r in range(0, 6)))

REGISTRY["next_permutation"].reference = ref.next_permutation
REGISTRY["prev_permutation"].reference = ref.prev_permutation
cases("next_permutation",
      ([], [False, []], "empty or single element"),
      ([5], [False, [5]], "empty or single element"),
      ([1, 2, 2], [True, [2, 1, 2]], "duplicates"),
      ([3, 2, 1], [False, [1, 2, 3]], "ordering"))
cases("prev_permutation",
      ([], [False, []], "empty or single element"),
      ([5], [False, [5]], "empty or single element"),
      ([2, 1, 2], [True, [1, 2, 2]], "duplicates"),
      ([1, 2, 3], [False, [3, 2, 1]], "ordering"))
for name in ("next_permutation", "prev_permutation"):
    exhaust(name, arrays(5))

# --- sets ---------------------------------------------------------------------

REGISTRY["is_subset"].reference = ref.is_subset
REGISTRY["is_superset"].reference = ref.is_superset
REGISTRY["is_disjoint"].reference = ref.is_disjoint
REGISTRY["symmetric_difference"].reference = ref.symmetric_difference
SET3 = [list(t) for n in range(5) for t in itertools.combinations((0, 1, 2, 3), n)]
cases("is_subset",
      (([], [1]), True, "empty first set"),
      (([], []), True, "empty first set"),
      (([1, 2], [1, 2]), True, "equal sets"),
      (([1], [1, 2]), True, "direction"),
      (([1, 2], [1]), False, "direction"))
cases("is_superset",
      (([], [1]), False, "empty first set"),
      (([], []), True, "empty first set"),
      (([1, 2], [1, 2]), True, "equal sets"),
      (([1, 2], [1]), True, "direction"),
      (([1], [1, 2]), False, "direction"))
cases("is_disjoint",
      (([], [1]), True, "empty first set"),
      (([], []), True, "equal sets"),
      (([1], [1]), False, "equal sets"),
      (([1], [2]), True, "ordering"))
cases("symmetric_difference",
      (([], []), [], "empty inputs"),
      (([], [1]), [1], "empty inputs"),
      (([1, 2], [2, 3]), [1, 3], "inputs"))
for name in ("is_subset", "is_superset", "is_disjoint", "symmetric_difference"):
    exhaust(name, ((a, b) for a in SET3 for b in SET3))

# --- strings ------------------------------------------------------------------

REGISTRY["count_substring"].reference = ref.count_substring
cases("count_substring",
      (("abc", ""), 0, "empty sub"),
      (("", ""), 0, "empty sub"),
      (("a", "ab"), 0, "sub longer than s"),
      (("aaa", "aa"), 1, "overlap"),
      (("abab", "ab"), 2, "overlap"))
exhaust("count_substring", ((a, b) for a in ("", "a", "aa", "aaa", "aba", "abab", "baba", "aaaa")
                            for b in ("", "a", "b", "aa", "ab", "ba", "aaa")))

REGISTRY["reverse"].reference = ref.reverse
CODEPOINT = ("cpp", "cs", "go", "js", "ts")
cases("reverse",
      ("", "", "empty input"),
      ("a", "a", "unit"),
      ("abc", "cba", "unit"),
      ("héllo", "olléh", "unit", CODEPOINT),
      ("a😀b", "b😀a", "unit", CODEPOINT))

BMP = ("go", "java", "cs", "js", "ts", "py")
FAILS = ("go", "java", "cs", "js", "ts", "py")
cases("with_char_at",
      (("abc", 1, "x"), "axc", "index"),
      (("abc", 0, "x"), "xbc", "index"),
      (("abc", 2, "x"), "abx", "index"),
      (("abc", -1, "x"), Error, "negative index", FAILS),
      (("abc", 3, "x"), Error, "out of range", FAILS),
      (("", 0, "x"), Error, "out of range", FAILS),
      (("héllo", 1, "x"), "hxllo", "index", BMP),
      (("😀b", 1, "x"), "😀x", "index", ("go", "js", "ts", "py")))

REGISTRY["split_n"].reference = ref.split_n
cases("split_n",
      (("a,b,c", ",", 1), ["a,b,c"], "n"),
      (("a,b", ",", 5), ["a", "b"], "fewer separators than n - 1"),
      (("a,,b", ",", 3), ["a", "", "b"], "empty pieces"),
      (("a,b,c,d", ",", 2), ["a", "b,c,d"], "n"),
      (("a--b", "--", 2), ["a", "b"], "n"),
      (("", ",", 2), [""], "n"),
      ((",", ",", 2), ["", ""], "empty pieces"),
      (("abc", "", 2), Error, "empty sep", ("cpp", "js", "ts")))

for name, fn in (("trim", ref.trim), ("trim_start", ref.trim_start), ("trim_end", ref.trim_end)):
    REGISTRY[name].reference = fn
    exhaust(name, ("", " ", "a", " a", "a ", " a b ", "\t\n\v\f\r x \r\f\v\n\t", " a ", "   "))
cases("trim", ("   ", "", "all whitespace or empty"), (" a ", "a", "whitespace"), (" a", " a", "whitespace"))
cases("trim_start", (" a ", "a ", "whitespace"), ("", "", "all whitespace or empty"))
cases("trim_end", (" a ", " a", "whitespace"), ("", "", "all whitespace or empty"))

REGISTRY["replace_all"].reference = ref.replace_all
REGISTRY["replace_first"].reference = ref.replace_first
cases("replace_all",
      (("aaa", "a", "bb"), "bbbbbb", "matching"),
      (("aXbXc", "X", ""), "abc", "matching"),
      (("aaaa", "aa", "a"), "aa", "overlapping matches"),
      (("a.b", ".", "x"), "axb", "matching"),
      (("abc", "", "x"), Error, "empty old", ("cpp",)))
cases("replace_first",
      (("aaa", "a", "bb"), "bbaa", "matching"),
      (("abc", "z", "x"), "abc", "matching"),
      (("a.b.c", ".", "x"), "axb.c", "matching"),
      (("abc", "", "x"), Error, "empty old", ("cpp", "cs")))

REGISTRY["repeat"].reference = ref.repeat
cases("repeat",
      (("ab", 0), "", "n == 0"),
      (("ab", 3), "ababab", "cost"),
      (("", 3), "", "n == 0"),
      (("ab", -1), Error, "negative n", ("cs",)))

# --- math ---------------------------------------------------------------------

REGISTRY["sum"].reference = ref.int_sum
cases("sum",
      ([], 0, "empty input"),
      ([1, 2, 3], 6, "integers"),
      ([-5, 5], 0, "integers"))
exhaust("sum", arrays(5))
randoms("sum", rand_arrays(rng, 40, 64))

REGISTRY["sum_float"].reference = math.fsum
cases("sum_float",
      ([], 0.0, "empty input"),
      ([0.1, 0.2, 0.3], 0.6, "integers"),
      ([1e308, 1e308, -1e308], float("inf"), "a total past the type's range"),
      ([1.0, float("inf")], float("inf"), "an infinity or a NaN among the values"),
      ([float("inf"), float("-inf")], float("nan"), "an infinity or a NaN among the values"),
      ([1.0, float("nan")], float("nan"), "an infinity or a NaN among the values"),
      ([1e100, 1.0, -1e100], 1.0, "space"),
      ([0.1] * 10, 1.0, "space"),
      # Spacing is 2 up here. An exact tie goes to the even mantissa, and anything below it breaks the tie.
      ([1e16, 1.0], 1e16, "space"),
      ([1e16, 3.0], 10000000000000004.0, "space"),
      ([1e16, 1.0, 1e-16], 10000000000000002.0, "space"),
      ([-1e16, -1.0, -1e-16], -10000000000000002.0, "space"),
      ([10000000000000002.0, 1.0, -1e-16], 10000000000000002.0, "space"),
      ([-10000000000000002.0, -1.0, 1e-16], -10000000000000002.0, "space"))


def float_arrays():
    for _ in range(60):
        yield [rng.uniform(-1e6, 1e6) * 10 ** rng.randint(-8, 8) for _ in range(rng.randint(1, 30))]


randoms("sum_float", float_arrays())

REGISTRY["max"].reference = ref.int_max
REGISTRY["min"].reference = ref.int_min
EMPTY_MAX = ("js", "ts", "go")
for name in ("max", "min"):
    cases(name, ([], Error, "empty input", EMPTY_MAX))
    cases(name, ([5], 5, "arity"))
    exhaust(name, (a for a in arrays(5) if a))
    randoms(name, (a for a in rand_arrays(rng, 40, 64) if a))

NAN = float("nan")
C_ONLY = ("c",)
JS_MAX = ("js", "ts")  # Math.max at every step: their own docstring promises a NaN anywhere propagates
cases("max_float",
      ([NAN, 1.0, 2.0], NAN, "NaN follows C's >"),
      ([1.0, NAN, 2.0], 2.0, "NaN follows C's >", C_ONLY),
      ([1.0, NAN, 2.0], NAN, "NaN follows C's >", JS_MAX))
cases("min_float",
      ([NAN, 1.0, 2.0], NAN, "NaN follows C's >"),
      ([1.0, NAN, 0.5], 0.5, "NaN follows C's >", C_ONLY),
      ([1.0, NAN, 0.5], NAN, "NaN follows C's >", JS_MAX))

REGISTRY["max_by"].reference = ref.max_by_abs
REGISTRY["min_by"].reference = ref.min_by_abs
for name in ("max_by", "min_by"):
    cases(name, ([], Error, "empty input", ("js", "ts")))
    exhaust(name, (a for a in arrays(4, (-2, -1, 0, 1, 2)) if a))
cases("max_by", ([-3, 3], -3, "ties"))
cases("min_by", ([-1, 1, 5], -1, "ties"))

REGISTRY["gcd"].reference = ref.gcd
REGISTRY["lcm"].reference = ref.lcm
GCD_ALPHA = (-4, -1, 0, 1, 2, 6)
cases("gcd",
      ([], 0, "empty input"),
      ([0, 5], 5, "zero elements"),
      ([-4, 6], 2, "sign"),
      ([12, 18, 8], 2, "input"))
cases("lcm",
      ([], 1, "empty input"),
      ([3, 0, 4], 0, "zero elements"),
      ([-4, 6], 12, "sign"),
      ([4, 6], 12, "overflow containment"))
for name in ("gcd", "lcm"):
    exhaust(name, arrays(3, GCD_ALPHA))
    randoms(name, rand_arrays(rng, 30, 8, -40, 40))

cases("abs", (-5, 5, "semantics"), (5, 5, "semantics"), (0, 0, "semantics"))
cases("abs_float",
      (float("nan"), float("nan"), "semantics"),
      (-0.0, -0.0, "semantics"),
      (-1.5, 1.5, "semantics"))

REGISTRY["idiv"].reference = ref.idiv
cases("idiv", ((-7, 2), -3, "truncation"), ((7, -2), -3, "truncation"), ((7, 2), 3, "truncation"), ((6, 3), 2, "truncation"))
exhaust("idiv", ((a, b) for a in range(-9, 10) for b in range(-3, 4) if b != 0))

REGISTRY["sign"].reference = ref.sign
cases("sign", (0, 0, "zero"), (-9, -1, "result type"), (9, 1, "result type"))
exhaust("sign", (x for x in (INT_MIN, INT_MIN + 1, -1, 0, 1, INT_MAX)))
cases("sign_float",
      (-0.0, 0, "floats"),
      (float("nan"), 0, "floats"),
      (-1.5, -1, "floats"),
      (1.5, 1, "floats"),
      (float("-inf"), -1, "floats"))

REGISTRY["saturating_add"].reference = ref.saturating_add32
REGISTRY["saturating_sub"].reference = ref.saturating_sub32
EDGE = (INT_MIN, INT_MIN + 1, -2, -1, 0, 1, 2, INT_MAX - 1, INT_MAX)
cases("saturating_add", ((INT_MAX, 1), INT_MAX, "the bounds"), ((INT_MIN, -1), INT_MIN, "the bounds"))
cases("saturating_sub", ((INT_MIN, 1), INT_MIN, "the bounds"), ((INT_MAX, -1), INT_MAX, "the bounds"))
for name in ("saturating_add", "saturating_sub"):
    exhaust(name, ((a, b) for a in EDGE for b in EDGE))

REGISTRY["popcount"].reference = ref.popcount32
exhaust("popcount", (x for x in (0, 1, 3, 255, 1023, -1, -2, INT_MIN, INT_MAX, 5)))
cases("popcount", (0, 0, "zero"), (-1, 32, "negative input"))

TZ_32 = ("js", "ts")
TZ_ERR = ("py", "rb")
cases("trailing_zeros",
      (0, 32, "zero", TZ_32),
      (0, Error, "zero", TZ_ERR),
      (8, 3, "cost"),
      (1, 0, "cost"),
      (12, 2, "cost"),
      (-8, 3, "negative input", TZ_32),
      (-1, Error, "negative input", TZ_ERR))

REGISTRY["bit_width"].reference = ref.bit_width32
cases("bit_width", (0, 0, "zero"), (1, 1, "cost"), (5, 3, "cost"), (-1, 32, "negative input"), (INT_MIN, 32, "negative input"))
exhaust("bit_width", (x for x in (2, 3, 4, 255, 256, INT_MAX)))

REGISTRY["minmax"].reference = ref.minmax
cases("minmax",
      ([], Error, "empty input", ("go", "java", "cs", "js", "ts", "py")),
      ([5], [5, 5], "ties"),
      ([3, 1, 2], [1, 3], "passes"))
exhaust("minmax", (a for a in arrays(5) if a))
randoms("minmax", (a for a in rand_arrays(rng, 40, 64) if a))
cases("minmax", ([], None, "empty input", ("rs",)))

REGISTRY["pow"].reference = ref.int_pow
cases("pow",
      ((0, 0), 1, "exp == 0"),
      ((5, 0), 1, "exp == 0"),
      ((3, 4), 81, "result"),
      ((-2, 3), -8, "result"),
      ((2, 10), 1024, "cost"),
      ((3, 34), 16677181699666569, "Why Go qualifies"),
      ((2, -1), Error, "exp", ("go",)))
exhaust("pow", ((a, e) for a in range(-3, 4) for e in range(0, 8)))

REGISTRY["mod_pow"].reference = ref.mod_pow
MOD_FAILS = ("go", "rs", "java", "js", "ts")
cases("mod_pow",
      ((-2, 3, 5), 2, "result"),
      ((7, 5, 1), 0, "mod"),
      ((5, 0, 7), 1, "exp == 0"),
      ((5, 0, 1), 0, "exp == 0"),
      ((2, 10, 1000), 24, "cost"),
      ((2, 2, 0), Error, "mod", MOD_FAILS),
      ((2, 2, -1), Error, "mod", MOD_FAILS),
      ((2, -1, 5), Error, "exp", MOD_FAILS))
exhaust("mod_pow", ((b, e, m) for b in range(-5, 6) for e in range(0, 7) for m in range(1, 8)))

# --- nullish ------------------------------------------------------------------

REGISTRY["or_if_null"].reference = ref.or_if_null
REGISTRY["or_if_falsy"].reference = ref.or_if_falsy_ints
REGISTRY["or_if_falsy_str"].reference = ref.or_if_falsy_strs
ARITY_2_4 = [a for a in arrays(4, (None, 0, 5)) if 2 <= len(a) <= 4]
NO_ARGS = ("cs", "java", "go", "rs", "js", "ts", "py", "rb")
cases("or_if_null",
      ([None, 0, 10], 0, "The falsy set"),
      ([None, None], None, "The falsy set"),
      ([], None, "The falsy set", NO_ARGS))
exhaust("or_if_null", ARITY_2_4)
cases("or_if_falsy",
      ([0, 10], 10, "The falsy set"),
      ([0, 0], 0, "The falsy set"),
      ([5, 0], 5, "The falsy set"),
      ([], 0, "The falsy set", ("cs", "go", "rs")),
      ([], None, "The falsy set", ("java", "js", "ts", "py", "rb")))
exhaust("or_if_falsy", (a for a in arrays(4, (0, 5, -1)) if 2 <= len(a) <= 4))
cases("or_if_falsy_str",
      (["", "a"], "a", "The falsy set"),
      (["", ""], "", "The falsy set"),
      (["b", "a"], "b", "The falsy set"),
      (["", "", "c"], "c", "The falsy set"))

MODULES = ("collections", "search", "combinatorics", "sets", "strings", "math", "nullish")
