from collections.abc import Callable, Iterable


def count_if[T](values: Iterable[T], predicate: Callable[[T], bool], /) -> int:
    """Return how many values in `values` satisfy `predicate`.

        >>> count_if([3, -1, 4, -1, 5], lambda x: x < 0)
        2
        >>> count_if([], bool)
        0

    Makes one pass and allocates nothing, so a generator — or any other
    once-only source — works and is not materialized:

        >>> count_if((x * x for x in range(10)), lambda n: n % 2 == 0)
        5

    The reflex is `len([x for x in values if predicate(x)])`, which builds
    a whole list only to read its length, and fails outright on an
    iterator of unknown size the caller cannot afford to keep. The shorter
    `sum(1 for x in values if predicate(x))` fixes the allocation and is
    still a fold assembled out of general parts at every call site: it
    names `sum` for an operation that is not addition, and the `1` is
    doing the counting. The nearest thing Python has to the operation
    itself is `list.count`, which matches a value rather than a
    predicate.

    The predicate is called exactly once per element and its result is
    read for truth, so a predicate returning a match object or a list
    counts the same way `if` would.

    See docs/modules/collections.md.
    """
    total = 0
    for value in values:
        if predicate(value):
            total += 1
    return total
