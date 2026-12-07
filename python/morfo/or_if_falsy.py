import numbers
from typing import overload


def _is_falsy(v: object) -> bool:
    """Check if a value is falsy by morfo's definition."""
    # Python's own rule, in Python's own order: __bool__ decides for a type
    # that defines it, and only a type without one is measured by __len__.
    # Asking __len__ alone got both directions wrong — a class whose __bool__
    # returns False was truthy here and falsy to `or`, and, worse, one whose
    # __bool__ returns True on a zero __len__ was falsy here, which is the
    # type's own author being overruled. Looked up on the type, since that is
    # where Python looks: an instance attribute named __bool__ is ignored.
    # This comes first because the builtins (None, False, numbers, str and
    # the containers) all answer through one of the two, and so does a
    # subclass of one that overrides it: comparing to 0 or measuring a str
    # first would overrule it, and `Decimal("sNaN") == 0` raises.
    if hasattr(type(v), '__bool__'):
        return not v
    if hasattr(type(v), '__len__'):
        return len(v) == 0
    # numbers.Number, not (int, float): a numeric type of the caller's own
    # with neither protocol, whose zero is still a zero. Every stdlib number
    # has __bool__ and was answered above.
    if isinstance(v, numbers.Number):
        return v == 0
    return False


# With no argument there is nothing to return but None; with one or more,
# the answer is one of them.
@overload
def or_if_falsy() -> None: ...
@overload
def or_if_falsy[T](first: T, /, *rest: T) -> T: ...


def or_if_falsy(*values):
    """
    Returns the first truthy argument, where falsy is: False, 0, empty string,
    empty collections, None, and whatever a type's own __bool__ or __len__
    calls empty.

        morfo.or_if_falsy(0, 10)              # returns 10
        morfo.or_if_falsy("", "default")      # returns "default"
        morfo.or_if_falsy(False, True)        # returns True
        morfo.or_if_falsy([], [1, 2])         # returns [1, 2]

    It answers as `or` does on every value but one kind: a numbers.Number
    with neither __bool__ nor __len__ that equals 0 is falsy here, and
    truthy to `or`.
    """
    for v in values:
        if not _is_falsy(v):
            return v
    return values[-1] if values else None
