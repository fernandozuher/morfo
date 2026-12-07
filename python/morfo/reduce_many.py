from collections.abc import Callable, Iterable
from typing import overload

@overload
def reduce_many[T, A, B](
    values: Iterable[T],
    opa: Callable[[A, T], A],
    seeda: A,
    opb: Callable[[B, T], B],
    seedb: B,
    /,
) -> tuple[A, B]: ...
@overload
def reduce_many[T, A, B, C](
    values: Iterable[T],
    opa: Callable[[A, T], A],
    seeda: A,
    opb: Callable[[B, T], B],
    seedb: B,
    opc: Callable[[C, T], C],
    seedc: C,
    /,
) -> tuple[A, B, C]: ...
@overload
def reduce_many[T, A, B, C, D](
    values: Iterable[T],
    opa: Callable[[A, T], A],
    seeda: A,
    opb: Callable[[B, T], B],
    seedb: B,
    opc: Callable[[C, T], C],
    seedc: C,
    opd: Callable[[D, T], D],
    seedd: D,
    /,
) -> tuple[A, B, C, D]: ...
@overload
def reduce_many[T, A, B, C, D, E](
    values: Iterable[T],
    opa: Callable[[A, T], A],
    seeda: A,
    opb: Callable[[B, T], B],
    seedb: B,
    opc: Callable[[C, T], C],
    seedc: C,
    opd: Callable[[D, T], D],
    seedd: D,
    ope: Callable[[E, T], E],
    seede: E,
    /,
) -> tuple[A, B, C, D, E]: ...
@overload
def reduce_many[T, A, B, C, D, E, F](
    values: Iterable[T],
    opa: Callable[[A, T], A],
    seeda: A,
    opb: Callable[[B, T], B],
    seedb: B,
    opc: Callable[[C, T], C],
    seedc: C,
    opd: Callable[[D, T], D],
    seedd: D,
    ope: Callable[[E, T], E],
    seede: E,
    opf: Callable[[F, T], F],
    seedf: F,
    /,
) -> tuple[A, B, C, D, E, F]: ...
@overload
def reduce_many[T, A, B, C, D, E, F, G](
    values: Iterable[T],
    opa: Callable[[A, T], A],
    seeda: A,
    opb: Callable[[B, T], B],
    seedb: B,
    opc: Callable[[C, T], C],
    seedc: C,
    opd: Callable[[D, T], D],
    seedd: D,
    ope: Callable[[E, T], E],
    seede: E,
    opf: Callable[[F, T], F],
    seedf: F,
    opg: Callable[[G, T], G],
    seedg: G,
    /,
) -> tuple[A, B, C, D, E, F, G]: ...
@overload
def reduce_many[T, A, B, C, D, E, F, G, H](
    values: Iterable[T],
    opa: Callable[[A, T], A],
    seeda: A,
    opb: Callable[[B, T], B],
    seedb: B,
    opc: Callable[[C, T], C],
    seedc: C,
    opd: Callable[[D, T], D],
    seedd: D,
    ope: Callable[[E, T], E],
    seede: E,
    opf: Callable[[F, T], F],
    seedf: F,
    opg: Callable[[G, T], G],
    seedg: G,
    oph: Callable[[H, T], H],
    seedh: H,
    /,
) -> tuple[A, B, C, D, E, F, G, H]: ...
@overload
def reduce_many[T](values: Iterable[T], /, *folds: object) -> tuple: ...


def reduce_many(values, /, *folds):
    """Run every fold over `values` in one pass.

    Folds are given as alternating operation and seed arguments; the
    results come back positionally, each keeping its own accumulator
    type:

        total, biggest, joined = reduce_many(
            read(int, 5),
            operator.add, 0,
            max, -math.inf,
            lambda a, v: a + str(v), "",
        )

    Consumes `values` once, so it works on generators. Empty input
    returns the seeds. See docs/modules/collections.md.
    """
    if len(folds) % 2 != 0:
        raise TypeError(
            "morfo.reduce_many: expected alternating operation and seed arguments"
        )

    operations = folds[0::2]
    accumulators = list(folds[1::2])

    for value in values:
        for i, operation in enumerate(operations):
            accumulators[i] = operation(accumulators[i], value)

    return tuple(accumulators)
