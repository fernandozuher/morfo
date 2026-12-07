from collections.abc import Callable, Iterator
from typing import Any, overload

from .common import next_line_tokens

_SUPPORTED = (list, tuple, set, frozenset)


# An overload to a container, since the set of them is closed: each names
# what comes back, where a `Callable[[Iterator[T]], C]` would promise any
# callable and the function refuses all but these four.
@overload
def readln[T](cast: Callable[[str], T], container: None = None) -> Iterator[T]: ...
@overload
def readln[T](cast: Callable[[str], T], container: type[list[Any]]) -> list[T]: ...
@overload
def readln[T](cast: Callable[[str], T], container: type[tuple[Any, ...]]) -> tuple[T, ...]: ...
@overload
def readln[T](cast: Callable[[str], T], container: type[set[Any]]) -> set[T]: ...
@overload
def readln[T](cast: Callable[[str], T], container: type[frozenset[Any]]) -> frozenset[T]: ...


def readln(cast, container=None):
    """Read a line, split it on whitespace, and cast each token.

    Without `container`, returns a lazy iterator (a map object) over the
    cast tokens. With `container` (list, tuple, set, or frozenset),
    collects the cast tokens into it instead.

    Examples:
        vec = readln(int, list)     # "1 2 3" -> [1, 2, 3]
        it = readln(int)            # lazy iterator over cast ints
        words = readln(str, set)    # deduplicated tokens
    """
    mapped = map(cast, next_line_tokens())

    if container is None:
        return mapped

    if container not in _SUPPORTED:
        raise TypeError(f"morfo.readln: unsupported container {container!r}; expected one of {_SUPPORTED}")

    return container(mapped)
