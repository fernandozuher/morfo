def or_if_none[T](*values: T | None) -> T | None:
    """
    Returns the first non-None argument.

    Pure null-coalescing: zero, empty strings, and False are all valid values.
    A zero or empty string won't trigger the fallback.

        morfo.or_if_none(None, 0, 10)      # returns 0
        morfo.or_if_none(None, "", "hi")  # returns ""
        morfo.or_if_none(None, None, 42)  # returns 42
    """
    for v in values:
        if v is not None:
            return v
    return values[-1] if values else None
