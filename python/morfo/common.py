import operator
import sys


# Shared stdin tokenizer used by read(), readln() and the two skips. Mirrors
# C++'s operator>> stream semantics: whitespace (spaces, tabs, newlines) is
# just a delimiter, not a line boundary.
#
# One line is read at a time, never all of stdin up front. This matters for
# interactive use: sys.stdin.read() blocks until EOF no matter how many
# lines have been typed, while sys.stdin.readline() blocks only until the
# next newline.
#
# The line is split once, by str.split(), and its tokens are handed out of
# the list: a token costs an index, not a search of the line for its two
# ends. Whitespace is what str.isspace() says it is.

# The tokens of the line in hand, and how many of them have been handed out.
_tokens = []
_index = 0

# Which sys.stdin the tokens above came from. Reading the attribute fresh on
# every call is what lets a caller swap sys.stdin for a fixture; buffering
# would defeat that, so a swap drops whatever is still buffered from the
# previous stream.
_source = None

# What a readline() returned past its first newline: a stream of the
# caller's own may hand out several lines at once.
_pending = []


def _fill():
    """Takes the next line that holds a token. Returns False at end of input."""
    global _tokens, _index, _source

    if _source is not sys.stdin:
        _source = sys.stdin
        _pending.clear()

    readline = sys.stdin.readline
    while True:
        line = _pending.pop() if _pending else readline()
        tokens = line.split()
        if tokens:
            # Nearly always the whole of what was read: one line.
            if line.find("\n", 0, -1) != -1:
                cut = line.find("\n") + 1
                _pending.append(line[cut:])
                tokens = line[:cut].split()
                if not tokens:
                    continue
            _tokens = tokens
            _index = 0
            return True
        if not line:
            _tokens = []
            _index = 0
            return False
        if line.find("\n", 0, -1) != -1:
            _pending.append(line[line.find("\n") + 1 :])


def next_token():
    """Reads the next whitespace-delimited token, skipping any leading
    whitespace (including newlines) first.

    Raises EOFError at end of input rather than returning "", which
    read(str) would hand back as a legitimate-looking empty token and
    read(int) would only reject by accident."""
    global _index

    # The commonest call, kept to an index: past the last token of the line
    # the index fails, and the next line is taken.
    if _source is sys.stdin:
        try:
            token = _tokens[_index]
        except IndexError:
            pass
        else:
            _index += 1
            return token

    if not _fill():
        raise EOFError("morfo: end of input while reading a token")

    _index = 1
    return _tokens[0]


def next_tokens(n, cast):
    """Reads the next `n` tokens, over as many lines as they take, and
    returns them cast, in a list.

    A line's tokens are cast before the next line is read. When the cast
    refuses one, the cursor is left just past it, as if the tokens had been
    read one by one."""
    global _index

    need = operator.index(n)
    out = []
    append = out.append
    extend = out.extend
    while need > 0:
        tokens = _tokens
        start = _index
        left = len(tokens) - start
        if left == 0 or _source is not sys.stdin:
            if not _fill():
                raise EOFError("morfo: end of input while reading a token")
            continue

        if left == 1:
            # A token to a line, which is what a column of input is.
            _index = start + 1
            append(cast(tokens[start]))
            need -= 1
            continue

        if left <= need:
            _index = stop = len(tokens)
            taken = tokens[start:] if start else tokens
            need -= left
        else:
            _index = stop = start + need
            taken = tokens[start:stop]
            need = 0
        done = len(out)
        try:
            extend(map(cast, taken))
        except BaseException:
            if _tokens is tokens and _index == stop:
                _index = start + len(out) - done + 1
            raise
    return out


def skip_tokens(n):
    """Discards the next `n` tokens, over as many lines as they take."""
    global _index

    need = operator.index(n)
    while need > 0:
        left = len(_tokens) - _index
        if left == 0 or _source is not sys.stdin:
            if not _fill():
                raise EOFError("morfo: end of input while reading a token")
            continue

        if left <= need:
            _index += left
            need -= left
        else:
            _index += need
            need = 0


def next_line_tokens():
    """Reads what is left of the line in hand, or the next non-blank line
    when nothing is, and returns its tokens — mirrors C++'s
    `std::getline(is >> std::ws, line)`, split.

    Raises EOFError at end of input, as next_token does."""
    global _index

    if _index == len(_tokens) or _source is not sys.stdin:
        if not _fill():
            raise EOFError("morfo: end of input while reading a line")

    tokens = _tokens[_index:] if _index else _tokens
    _index = len(_tokens)
    return tokens
