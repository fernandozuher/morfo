from collections.abc import Iterable


def minmax[T](values: Iterable[T], /) -> tuple[T, T]:
    """Return the smallest and the largest element of `values` together,
    in **one** pass.

        >>> minmax([3, 1, 2])
        (1, 3)
        >>> minmax([7])
        (7, 7)
        >>> lo, hi = minmax("morfo")
        >>> lo, hi
        ('f', 'r')

    One pass, so a once-only source works, which `min(xs), max(xs)` cannot
    do — the second call finds the generator already spent:

        >>> minmax(x * x - 4 * x for x in range(6))
        (-4, 5)
        >>> squares = (x * x for x in range(3))
        >>> min(squares), max(squares)
        Traceback (most recent call last):
            ...
        ValueError: max() iterable argument is empty

    Of equal smallest elements the **first** is returned, and of equal
    largest the **first** too, as the builtins do:

        >>> minmax([2, 1.0, 1, 2.0])
        (1.0, 2)
        >>> minmax([2.0, 1, 1.0, 2])
        (1, 2.0)

    An empty input is an error, as it is for `min` and `max`:

        >>> minmax([])
        Traceback (most recent call last):
            ...
        ValueError: minmax() arg is an empty iterable

    Comparison follows the builtins exactly — an element replaces the
    smallest when it is `<` it and the largest when it is `>` it — so the
    answer is `(min(xs), max(xs))` on any input, NaN included.

    O(n) comparisons, O(1) space.

    See docs/modules/math.md.
    """
    it = iter(values)
    try:
        lo = hi = next(it)
    except StopIteration:
        raise ValueError("minmax() arg is an empty iterable") from None
    for value in it:
        if value < lo:
            lo = value
        if value > hi:
            hi = value
    return lo, hi
