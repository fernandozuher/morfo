from bisect import bisect_left
from collections.abc import Sequence


def binary_search[T](values: Sequence[T], x: T, /) -> bool:
    """Return whether `x` is present in `values`, which must already be
    sorted ascending: a `bool`, not a position.

        >>> binary_search([1, 2, 3, 5, 8], 5)
        True
        >>> binary_search([1, 2, 3, 5, 8], 4)
        False
        >>> binary_search([], 1)
        False

    A value above every element is simply absent — the case the
    hand-written fold gets wrong:

        >>> binary_search([1, 2, 3], 9)
        False
        >>> binary_search([1, 2, 3], 0)
        False
        >>> binary_search([2, 2, 2], 2)
        True

    `bisect` gives the position and leaves the membership question to two
    statements at every call site: find the index, then check it is
    inside the list **and** holds the value. Forgetting the first check
    raises `IndexError` on a value above every element; forgetting the
    second answers `True` for anything that would sort in.

    An unsorted `values` gives an unspecified answer, never an exception.
    The lower bound is found with `<`, then the element there is compared
    with `==`. O(log n) comparisons, O(1) space.

    See docs/modules/search.md.
    """
    i = bisect_left(values, x)
    return i < len(values) and bool(values[i] == x)
