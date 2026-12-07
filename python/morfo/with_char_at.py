def with_char_at(s: str, i: int, c: str, /) -> str:
    """Return `s` with the character at `i` replaced by `c`, as a new
    string. `s` itself is never modified — the name says so.

        >>> with_char_at("hello", 0, "j")
        'jello'
        >>> with_char_at("hello", 4, "a")
        'hella'

    `i` is a **code point** index, which is what `str` is indexed by, so
    it means what the caller thinks even when the text is not ASCII:

        >>> with_char_at("héllo", 4, "0")
        'héll0'

    A Python string is immutable, so the operation the other nine hosts
    spell as an assignment is here the slice sandwich
    `s[:i] + c + s[i + 1:]` — correct, unreadable, written from scratch
    every time, and wrong in three quiet ways the moment `i` is not
    already known good. A negative `i` counts from the end and replaces
    some other character; an `i` past the end appends instead of raising;
    and a `c` longer than one character changes the string's length. All
    three are errors here:

        >>> with_char_at("hello", -1, "j")
        Traceback (most recent call last):
            ...
        IndexError: morfo.with_char_at: index -1 is negative
        >>> with_char_at("hello", 5, "j")
        Traceback (most recent call last):
            ...
        IndexError: morfo.with_char_at: index 5 out of range for length 5
        >>> with_char_at("hello", 0, "je")
        Traceback (most recent call last):
            ...
        ValueError: morfo.with_char_at: expected one character, got 'je'

    A negative index is rejected rather than counted from the end on
    purpose: `at` in docs/modules/collections.md is where that convention
    lives, and a string index that silently wraps is a bug factory.

    O(n), one allocation.

    See docs/modules/strings.md.
    """
    if len(c) != 1:
        raise ValueError(f"morfo.with_char_at: expected one character, got {c!r}")
    if i < 0:
        raise IndexError(f"morfo.with_char_at: index {i} is negative")
    if i >= len(s):
        raise IndexError(
            f"morfo.with_char_at: index {i} out of range for length {len(s)}"
        )
    return s[:i] + c + s[i + 1 :]
