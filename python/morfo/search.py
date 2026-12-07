from collections.abc import Sequence


def search[T](values: Sequence[T], sub: Sequence[T], /) -> int:
    """Return the index where `sub` first occurs inside `values` as a
    contiguous run, or -1 when it does not occur.

        >>> search([4, 1, 2, 3, 1, 2], [1, 2])
        1
        >>> search([4, 1, 2], [9])
        -1

    An empty `sub` is found at 0, and a `sub` longer than `values` is
    never found:

        >>> search([1, 2, 3], [])
        0
        >>> search([1, 2], [1, 2, 3])
        -1

    Python's own answer for a subsequence stops at `str.find`, which text
    has and a list does not: over a list the fold is a generator over
    `range(len(values))` with a comparison per candidate, written out at
    every call site, and its "not found" is a `next(..., -1)` that is easy
    to spell as a bare `next` and turn into a `StopIteration` instead.
    -1 is the answer `str.find` gives for the same question on text, so
    the two read alike.

    Elements are compared with `==`, one candidate position at a time:
    O(n*m) comparisons worst case and no allocation — no Boyer-Moore, no
    KMP, since preprocessing costs a table the caller did not ask for.

    See docs/modules/search.md.
    """
    n, m = len(values), len(sub)
    if m == 0:
        return 0
    if m > n:
        return -1
    return next(
        (
            i
            for i in range(n - m + 1)
            if all(values[i + j] == sub[j] for j in range(m))
        ),
        -1,
    )
