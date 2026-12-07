from collections.abc import Hashable, Iterable


def distinct[T: Hashable](values: Iterable[T], /) -> list[T]:
    """Return a new list of `values` with every duplicate removed, wherever
    it sits, keeping the **first** occurrence of each in the input's order.

        >>> distinct([1, 2, 1, 1, 3])
        [1, 2, 3]
        >>> distinct("mississippi")
        ['m', 'i', 's', 'p']
        >>> distinct([])
        []

    The input is never modified, and one pass is all it takes, so a
    generator works:

        >>> arr = [3, 1, 3, 2, 1]
        >>> distinct(arr), arr
        ([3, 1, 2], [3, 1, 3, 2, 1])
        >>> distinct(x % 3 for x in range(10))
        [0, 1, 2]

    Distinct, not adjacent: `unique_by` merges only neighbours, so it
    deduplicates fully only on sorted input, and sorting first hands the
    result back sorted rather than in the input's order.

    Sameness is Python's own, the one a `dict` key uses: `==` and the
    hash, so `1` is kept and a later `1.0` dropped. A container checks
    identity before `==`, so one NaN object listed twice is one element,
    while two distinct NaN objects, never equal, both stay:

        >>> distinct([1, True, 1.0, 2])
        [1, 2]
        >>> nan = float("nan")
        >>> len(distinct([nan, nan])), len(distinct([float("nan"), float("nan")]))
        (1, 2)

    Elements must be hashable — the price of O(n) — and an unhashable one
    raises `TypeError` rather than falling back to a quadratic scan:

        >>> distinct([[1], [1]])  # doctest: +IGNORE_EXCEPTION_DETAIL
        Traceback (most recent call last):
            ...
        TypeError: unhashable type: 'list'

    The reflex is `list(dict.fromkeys(values))`, which is what this is:
    correct and short, and read as a trick about dictionaries keeping
    insertion order rather than as the operation. `list(set(values))` is
    the other reflex, and it loses the order.

    O(n) expected, one hash per element.

    See docs/modules/collections.md.
    """
    return list(dict.fromkeys(values))
