from collections.abc import Callable


def unique_by[T, K](values: list[T], key: Callable[[T], K], /) -> list[T]:
    """Collapse each run of **adjacent** elements sharing a key to its
    first element, in place, and return the same list.

        >>> words = ["one", "two", "three", "four", "six"]
        >>> unique_by(words, len)
        ['one', 'three', 'four', 'six']
        >>> words
        ['one', 'three', 'four', 'six']

    The list handed back is the caller's own, shortened in place:

        >>> unique_by(words, len) is words
        True

    Adjacent, not distinct: `"six"` survives above because the other
    three-letter word is not next to it. That makes this a full
    deduplication on input already sorted by the key, and `sort` first
    otherwise:

        >>> unique_by(sorted(["one", "two", "three", "four", "six"], key=len),
        ...           len)
        ['one', 'four', 'three']
        >>> unique_by([], len)
        []

    The reflex Python fold is the `seen` set —
    `[x for x in values if (k := key(x)) not in seen and not seen.add(k)]` —
    or `list({key(x): x for x in values}.values())`, and neither is this
    operation. The first is distinct-by-key over the whole input, which
    costs a hash map and requires the key to be hashable; the second is
    distinct-by-key that keeps the **last** of each group, allocates a
    dict and returns a new list. Adjacent deduplication needs no hash, no
    allocation and no `__hash__` on the key at all — only `==` — which is
    the case that costs nothing and the one Python has no route to.

    Keys are compared with `==`, one call per element, O(1) space.

    See docs/modules/collections.md.
    """
    write = 0
    previous: K | None = None
    for value in values:
        k = key(value)
        if write == 0 or not k == previous:
            values[write] = value
            write += 1
            previous = k
    del values[write:]
    return values
