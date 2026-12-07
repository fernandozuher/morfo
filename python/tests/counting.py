"""What the cost tests count with: elements and keys that tally their comparisons,
sequences that tally their reads, and an input built to defeat a quickselect."""


class Tally:
    """Totals of each operation; reset() before the call under test."""

    def __init__(self):
        self.reset()

    def reset(self):
        self.lt = self.gt = self.eq = self.hashed = 0


class Counted:
    """An element or key: compared by value, every comparison tallied in `tally`."""

    __slots__ = ("value", "tally")

    def __init__(self, value, tally):
        self.value = value
        self.tally = tally

    def __lt__(self, other):
        self.tally.lt += 1
        return self.value < other.value

    def __gt__(self, other):
        self.tally.gt += 1
        return self.value > other.value

    def __eq__(self, other):
        self.tally.eq += 1
        return self.value == other.value

    def __hash__(self):
        self.tally.hashed += 1
        return hash(self.value)


class CountedSeq:
    """A Sequence counting its reads, to see what binary_search walks."""

    def __init__(self, items):
        self.items = items
        self.reads = 0

    def __len__(self):
        return len(self.items)

    def __getitem__(self, index):
        self.reads += 1
        return self.items[index]


class _Adversary:
    """McIlroy's "A Killer Adversary for Quicksort": answers comparisons so as to
    make any pivot rule choose badly, fixing each value only when it must.

    The elements' only state is an index into the shared `val`; a value starts as
    "gas" and is frozen the first time it is compared against another gas value.
    The order so far is consistent, so what the algorithm under test does with it
    is correct, only as slow as it can be made to be.
    """

    GAS = float("inf")

    __slots__ = ("val", "solid", "candidate", "comparisons")

    def __init__(self, n):
        self.val = [self.GAS] * n
        self.solid = 0
        self.candidate = 0
        self.comparisons = 0

    def compare(self, x, y):
        self.comparisons += 1
        val = self.val
        if val[x] == self.GAS and val[y] == self.GAS:
            if x == self.candidate:
                val[x] = self.solid
            else:
                val[y] = self.solid
            self.solid += 1
        if val[x] == self.GAS:
            self.candidate = x
        elif val[y] == self.GAS:
            self.candidate = y
        return val[x] - val[y]


class AdversaryElement:
    """Orders only by asking the adversary, and only with <."""

    __slots__ = ("adversary", "index")

    def __init__(self, adversary, index):
        self.adversary = adversary
        self.index = index

    def __lt__(self, other):
        return self.adversary.compare(self.index, other.index) < 0


def adversary(n):
    """A list of n elements in the adversary's power; `.adversary` holds its tallies."""
    a = _Adversary(n)
    return [AdversaryElement(a, i) for i in range(n)]
