from typing import SupportsIndex

from .common import skip_tokens


def skip_input(n: SupportsIndex = 1) -> None:
    """Read and discard `n` whitespace-delimited tokens (default 1), for
    input that must be consumed from stdin but isn't otherwise needed.

    Examples:
        skip_input()     # discard one token
        skip_input(3)    # discard 3 tokens
    """
    skip_tokens(n)
