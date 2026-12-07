from operator import index


def nth_element[T](values: list[T], k: int, /) -> T:
    """Rearrange `values` in place so that position `k` holds the element a
    full sort would put there, with nothing greater before it and nothing
    smaller after it, and return that element.

        >>> arr = [7, 2, 9, 4, 1]
        >>> nth_element(arr, 2)
        4
        >>> arr[2], sorted(arr[:2]), sorted(arr[3:])
        (4, [1, 2], [7, 9])

    The median is `nth_element(values, len(values) // 2)`, the smallest
    `k = 0` and the largest `k = len(values) - 1`:

        >>> nth_element([5, 3, 8, 1, 9, 2], 3)
        5
        >>> nth_element([5, 3, 8], 0), nth_element([5, 3, 8], 2)
        (3, 8)
        >>> nth_element(["pear", "fig", "kiwi"], 1)
        'kiwi'

    Each side is left in no particular order — that is what makes it
    cheaper than a sort. Repeated values are placed like any other:

        >>> arr = [3, 1, 3, 1, 3]
        >>> nth_element(arr, 1), nth_element(arr, 2), sorted(arr)
        (1, 3, [1, 1, 3, 3, 3])

    `k` must satisfy `0 <= k < len(values)`. A negative `k` is not counted
    from the end, so it is an error like one past the end, raised before
    the list is touched:

        >>> nth_element([1, 2, 3], 3)
        Traceback (most recent call last):
            ...
        IndexError: nth_element: k = 3 is out of range for a list of 3
        >>> nth_element([1, 2, 3], -1)
        Traceback (most recent call last):
            ...
        IndexError: nth_element: k = -1 is out of range for a list of 3
        >>> nth_element([], 0)
        Traceback (most recent call last):
            ...
        IndexError: nth_element: k = 0 is out of range for a list of 0

    The reflex is `sorted(values)[k]` or `values.sort()` then `values[k]`:
    O(n log n) for an O(n) question. `heapq.nsmallest(k + 1, values)[-1]`
    is O(n log k) and builds a list.

    Introselect: quickselect with a median-of-three pivot, falling back to
    sorting the remaining slice once the loop has narrowed `2 log2 n`
    times without finishing. Elements are compared with `<` alone. O(n)
    comparisons on average and O(n log n) at worst; O(1) extra space, bar
    the fallback, whose `sorted` copies the slice it sorts. No stability;
    NaN gives an unspecified arrangement.

    See docs/modules/collections.md.
    """
    k = index(k)
    n = len(values)
    if not 0 <= k < n:
        raise IndexError(
            f"nth_element: k = {k} is out of range for a list of {n}"
        )

    lo, hi = 0, n - 1
    depth = 2 * (n.bit_length() - 1)
    while lo < hi:
        if depth == 0:
            values[lo : hi + 1] = sorted(values[lo : hi + 1])
            break
        depth -= 1

        mid = (lo + hi) // 2
        if values[mid] < values[lo]:
            values[lo], values[mid] = values[mid], values[lo]
        if values[hi] < values[lo]:
            values[lo], values[hi] = values[hi], values[lo]
        if values[hi] < values[mid]:
            values[mid], values[hi] = values[hi], values[mid]
        pivot = values[mid]

        # Hoare's partition: afterwards everything in [lo, j] is <= pivot,
        # everything in [i, hi] is >= pivot, and whatever lies between
        # equals it and is already where a sort would put it. The bounds
        # keep an inconsistent ordering (NaN) from running off the slice.
        i, j = lo, hi
        while i <= j:
            while i <= hi and values[i] < pivot:
                i += 1
            while j >= lo and pivot < values[j]:
                j -= 1
            if i <= j:
                values[i], values[j] = values[j], values[i]
                i += 1
                j -= 1

        if k <= j:
            hi = j
        elif k >= i:
            lo = i
        else:
            break
    return values[k]
