def sign(n: int, /) -> int:
    """Return -1, 0 or 1, by the sign of `n`.

        >>> sign(-4)
        -1
        >>> sign(0)
        0
        >>> sign(9)
        1

    Python has no `math.sign`: the proposal was **rejected**, so nothing
    is coming, and the reflex spellings are all worse than they look.
    `(n > 0) - (n < 0)` — what this is — reads as a subtraction of two
    booleans and gets a comment every time it is written out.
    `math.copysign(1, n)` transfers a sign onto another value rather than
    reporting one: it answers a float, `1.0` for zero rather than `0`, and
    `-1.0` for `-0.0`. `n // abs(n)` raises on zero, and
    `(n > 0) - (n < 0)` written the other way round silently returns the
    sign negated.

    Integers only, and the result is an `int`, not the argument's type — a
    sign is one of three values. A float `sign` would owe an answer for
    `-0.0` and `NaN`, and `math.copysign` is already the float case.

    Two comparisons, no branches.

    See docs/modules/math.md.
    """
    return (n > 0) - (n < 0)
