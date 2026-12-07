def trailing_zeros(n: int, /) -> int:
    """Return how many zero bits sit below the lowest set bit of `n`.

        >>> trailing_zeros(1)
        0
        >>> trailing_zeros(12)
        2
        >>> trailing_zeros(1 << 40)
        40

    `n` must be positive. Zero has no lowest set bit, and a Python `int`
    has no width to answer with — the 32 or 64 every fixed-width host
    reports is a fact about its machine word, not about the number — so
    it is an error rather than a made-up bound. A negative `int` is an
    error for the same reason: Python's two's complement is notionally
    infinite, and a caller who reaches here with one almost always meant
    to pass `abs(n)`.

        >>> trailing_zeros(0)
        Traceback (most recent call last):
            ...
        ValueError: morfo.trailing_zeros: 0 has no width to answer with
        >>> trailing_zeros(-8)
        Traceback (most recent call last):
            ...
        ValueError: morfo.trailing_zeros: expected a positive integer, got -8

    `popcount` is not here: `int.bit_count` is it, since 3.10. There is
    no counterpart for this one, so the fold is
    `(n & -n).bit_length() - 1` — the isolate-the-lowest-bit trick, which
    is correct and unreadable and quietly answers -1 for zero — or
    `len(bin(n)) - len(bin(n).rstrip("0"))`, which allocates two strings
    to count bits.

    O(1) — one mask and one `bit_length`.

    See docs/modules/math.md.
    """
    if n == 0:
        raise ValueError("morfo.trailing_zeros: 0 has no width to answer with")
    if n < 0:
        raise ValueError(
            f"morfo.trailing_zeros: expected a positive integer, got {n}"
        )
    return (n & -n).bit_length() - 1
