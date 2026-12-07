from collections.abc import Sequence


def mismatch[T](a: Sequence[T], b: Sequence[T], /) -> int:
    """Return the first index at which `a` and `b` differ — equally, the
    length of their common prefix.

        >>> mismatch([1, 2, 3], [1, 2, 9])
        2
        >>> mismatch("abc", "xbc")
        0

    When one is a prefix of the other the answer is `min(len(a), len(b))`,
    so the result is always an index into both, and either being empty
    gives 0:

        >>> mismatch([1, 2], [1, 2, 3])
        2
        >>> mismatch([1, 2, 3], [1, 2, 3])
        3
        >>> mismatch([], [1])
        0

    The reflex fold is
    `next((i for i, (x, y) in enumerate(zip(a, b)) if x != y), None)`,
    which silently answers `None` — not an index — in exactly the case
    above, where one sequence runs out first and the two never actually
    differed. Every call site then owes a `None` check that the
    common-prefix reading does not need, and a caller who skips it slices
    with `None` and gets the whole sequence back. This is total: it never
    returns `None`, and never a negative index the way Java's
    `Arrays.mismatch` does for equal inputs.

    Elements are compared with `==`. O(min(n, m)) comparisons, no
    allocation.

    See docs/modules/search.md.
    """
    n = min(len(a), len(b))
    return next((i for i in range(n) if not a[i] == b[i]), n)
