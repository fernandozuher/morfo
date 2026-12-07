from collections.abc import Callable
from typing import SupportsIndex, overload

from .common import next_token, next_tokens


@overload
def read[T](cast: Callable[[str], T], n: None = None) -> T: ...
@overload
def read[T](cast: Callable[[str], T], n: SupportsIndex) -> list[T]: ...


def read(cast, n=None):
    """Read one whitespace-delimited token, or exactly `n` of them.

    Scalar mode (n=None): reads exactly one token and casts it with
    `cast`. Consumes exactly one token and leaves the rest — including
    the remainder of the current line — for the next read()/readln()
    call.

    Container mode (n given): reads exactly n tokens (may span lines),
    casts each with `cast`, and returns them as a list. Wrap the result
    in set()/tuple()/frozenset() for other shapes — no separate container
    argument needed.

    Examples:
        n = read(int)          # single token, cast
        raw = read(str)        # single token, raw string
        vec = read(int, 5)     # 5 tokens, cast, list (may span lines)
        uniq = set(read(str, 3))  # 3 tokens into a set
    """
    if n is None:
        return cast(next_token())
    return next_tokens(n, cast)
