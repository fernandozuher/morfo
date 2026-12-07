"""
Small reference implementations, written apart from every port.

These give the expected answers for the exhaustive and random cases, so that a
test never takes its answer from the function it tests. Each one uses the plain
way, on purpose not the library's algorithm: a linear scan where the library
does a binary search, a sort where it does a selection, and so on. A bug would
have to be made twice, in two different shapes, to go unseen.

Everything here works on Python lists of ints unless its name says otherwise.
"""

from __future__ import annotations

import itertools
import math
from collections import Counter


def even(x):
    return x % 2 == 0


def key3(x):
    return abs(x) % 3


def same_parity(a, b):
    return (a % 2) == (b % 2)


# --- collections --------------------------------------------------------------


def counter(v):
    return dict(sorted(Counter(v).items()))


def count(v, target):
    return len([x for x in v if x == target])


def count_if(v):
    return len(list(filter(even, v)))


def sort(v):
    return sorted(v)


def unique(v):
    return [x for x, _ in itertools.groupby(v)]


def unique_by(v):
    return [next(group) for _, group in itertools.groupby(v, key3)]


def reduce_many(v):
    """The two folds every port's case runs: a sum from 0 and a max from -1000000."""
    return [sum(v), max([-1000000, *v])]


def at(v, i):
    if i < -len(v) or i >= len(v):
        raise IndexError
    return v[i]


def is_sorted(v):
    return v == sorted(v)


def is_sorted_desc(v):
    return v == sorted(v, reverse=True)


def transform(v):
    return [x + 1 for x in v]


def partition(v):
    return [[x for x in v if even(x)], [x for x in v if not even(x)]]


def take_while(v):
    return list(itertools.takewhile(even, v))


def drop_while(v):
    return list(itertools.dropwhile(even, v))


def rotate(v, k):
    if not v:
        return []
    k %= len(v)
    return v[k:] + v[:k]


def chunk(v, n):
    return [v[i : i + n] for i in range(0, len(v), n)]


def windows(v, n):
    return [v[i : i + n] for i in range(len(v) - n + 1)]


def distinct(v):
    return list(dict.fromkeys(v))


def group_by(v):
    groups: dict[int, list[int]] = {}
    for x in v:
        groups.setdefault(key3(x), []).append(x)
    return dict(sorted(groups.items()))


def nth_element(v, k):
    return sorted(v)[k]


def merge(a, b):
    # The stable-sort spelling of a merge, which is what the contract says it equals.
    return sorted(a + b)


def smallest(v, k):
    return sorted(v)[:k]


def largest(v, k):
    return sorted(v, reverse=True)[:k]


def chunk_by(v):
    out: list[list[int]] = []
    for x in v:
        if out and same_parity(out[-1][-1], x):
            out[-1].append(x)
        else:
            out.append([x])
    return out


def zip_longest(a, b, fill):
    return [[x, y] for x, y in itertools.zip_longest(a, b, fillvalue=fill)]


# --- search -------------------------------------------------------------------


def lower_bound(v, x):
    return len([e for e in v if e < x])


def upper_bound(v, x):
    return len([e for e in v if e <= x])


def binary_search(v, x):
    return x in v


def search(v, sub):
    for i in range(len(v) - len(sub) + 1):
        if v[i : i + len(sub)] == sub:
            return i
    return -1


def mismatch(a, b):
    n = 0
    for x, y in zip(a, b):
        if x != y:
            break
        n += 1
    return n


# --- combinatorics ------------------------------------------------------------


def combinations(v, r):
    return [list(c) for c in itertools.combinations(v, r)]


def permutations(v, r):
    return [list(p) for p in itertools.permutations(v, r)]


def next_permutation(v):
    """The arrangement after v among its sorted distinct arrangements, and whether it did not wrap."""
    arrangements = sorted(set(itertools.permutations(v)))
    i = arrangements.index(tuple(v))
    if i + 1 < len(arrangements):
        return [True, list(arrangements[i + 1])]
    return [False, list(arrangements[0])]


def prev_permutation(v):
    arrangements = sorted(set(itertools.permutations(v)))
    i = arrangements.index(tuple(v))
    if i > 0:
        return [True, list(arrangements[i - 1])]
    return [False, list(arrangements[-1])]


# --- sets ---------------------------------------------------------------------


def is_subset(a, b):
    return all(x in b for x in a)


def is_superset(a, b):
    return all(x in a for x in b)


def is_disjoint(a, b):
    return not any(x in b for x in a)


def symmetric_difference(a, b):
    return sorted(({*a} | {*b}) - ({*a} & {*b}))


# --- math ---------------------------------------------------------------------


def int_sum(v):
    return sum(v)


def int_max(v):
    best = v[0]
    for x in v:
        if x > best:
            best = x
    return best


def int_min(v):
    best = v[0]
    for x in v:
        if x < best:
            best = x
    return best


def max_by_abs(v):
    """The first of the elements whose absolute value is the largest."""
    return next(x for x in v if abs(x) == max(map(abs, v)))


def min_by_abs(v):
    return next(x for x in v if abs(x) == min(map(abs, v)))


def gcd(v):
    return math.gcd(*v)


def lcm(v):
    return math.lcm(*v)


def sign(n):
    return (n > 0) - (n < 0)


def idiv(a, b):
    return int(a / b) if abs(a) < 2**52 else (abs(a) // abs(b)) * sign(a) * sign(b)


def minmax(v):
    return [min(v), max(v)]


def int_pow(base, exp):
    return base**exp


def mod_pow(base, exp, mod):
    return pow(base, exp, mod)


def popcount32(n):
    return bin(n & 0xFFFFFFFF).count("1")


def trailing_zeros(n):
    return len(bin(n)) - len(bin(n).rstrip("0"))


def trailing_zeros32(n):
    n &= 0xFFFFFFFF
    return 32 if n == 0 else trailing_zeros(n)


def bit_width32(n):
    return (n & 0xFFFFFFFF).bit_length()


def saturating_add32(a, b):
    return min(2**31 - 1, max(-(2**31), a + b))


def saturating_sub32(a, b):
    return min(2**31 - 1, max(-(2**31), a - b))


# --- strings ------------------------------------------------------------------


def count_substring(s, sub):
    if not sub:
        return 0
    n = i = 0
    while (i := s.find(sub, i)) != -1:
        n += 1
        i += len(sub)
    return n


def reverse(s):
    return s[::-1]


def split_n(s, sep, n):
    return s.split(sep, n - 1)


def trim(s):
    return s.strip(" \t\n\v\f\r")


def trim_start(s):
    return s.lstrip(" \t\n\v\f\r")


def trim_end(s):
    return s.rstrip(" \t\n\v\f\r")


def replace_all(s, old, new):
    return s.replace(old, new)


def replace_first(s, old, new):
    return s.replace(old, new, 1)


def repeat(s, n):
    return s * n


# --- nullish ------------------------------------------------------------------


def or_if_null(values):
    return next((x for x in values if x is not None), None)


def or_if_falsy_ints(values):
    for x in values:
        if x:
            return x
    return values[-1] if values else 0


def or_if_falsy_strs(values):
    for x in values:
        if x:
            return x
    return values[-1] if values else ""
