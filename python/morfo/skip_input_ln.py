from .common import next_line_tokens


def skip_input_ln() -> None:
    """Read and discard a full line, for input that must be consumed from
    stdin but isn't otherwise needed."""
    next_line_tokens()
