from collections.abc import Callable, Hashable, Iterable


def group_by[T, K: Hashable](
    values: Iterable[T], key: Callable[[T], K], /
) -> dict[K, list[T]]:
    """Return a dict from each key to the list of the elements of `values`
    that produced it, each list in the input's order and the keys in the
    order they were first seen.

        >>> group_by([3, 1, 4, 1, 5, 9, 2, 6], lambda x: x % 2)
        {1: [3, 1, 1, 5, 9], 0: [4, 2, 6]}
        >>> group_by(["fig", "pear", "kiwi", "date", "plum"], len)
        {3: ['fig'], 4: ['pear', 'kiwi', 'date', 'plum']}
        >>> group_by([], len)
        {}

    One pass, and `key` is called exactly once per element, so a
    generator works and a key with a cost is paid for once:

        >>> calls = []
        >>> def parity(x):
        ...     calls.append(x)
        ...     return x % 2
        >>> group_by((x for x in range(5)), parity)
        {0: [0, 2, 4], 1: [1, 3]}
        >>> calls
        [0, 1, 2, 3, 4]

    **Not `itertools.groupby`**, which groups **consecutive runs**: on
    unsorted input the same key comes back as several groups, and each
    group is an iterator that goes empty once the next one is read. Here
    every element with a key lands in that key's one list, wherever it
    sits:

        >>> from itertools import groupby
        >>> [(k, list(g)) for k, g in groupby([1, 3, 2, 5], lambda x: x % 2)]
        [(1, [1, 3]), (0, [2]), (1, [5])]
        >>> group_by([1, 3, 2, 5], lambda x: x % 2)
        {1: [1, 3, 5], 0: [2]}

    The page-level idiom is a `defaultdict(list)` and a loop, three
    statements for an operation with a name, and handing back a
    `defaultdict` whose lookup of a missing key quietly inserts one.

    Keys must be hashable. O(n) expected, one hash per element.

    See docs/modules/collections.md.
    """
    groups: dict[K, list[T]] = {}
    for value in values:
        # setdefault, not get then a store: one lookup, so one hash, for a
        # key seen for the first time as for any other.
        groups.setdefault(key(value), []).append(value)
    return groups
