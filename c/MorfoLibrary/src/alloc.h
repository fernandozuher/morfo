#ifndef MORFO_ALLOC_H
#define MORFO_ALLOC_H

/*
 * Allocation shared by read.c and readln.c. Not in include/: this is an
 * implementation detail, like tokenizer.h, and is not reachable by
 * consumers.
 */

#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

/*
 * An element count above this is always a bug rather than a real request:
 * it is what a negative int becomes when it converts to size_t, which is
 * how a caller following the documented `int n = morfo_read(int);` idiom
 * gets one. The bound is asserted rather than enforced because the
 * allocating paths already fail safely (morfo_alloc_exact below refuses
 * the multiply), while the non-allocating morfo_read_n_* write straight
 * into a caller-owned buffer and have nothing to fail on.
 */
#define MORFO_MAX_ELEMENTS (SIZE_MAX / 2)

/*
 * malloc for `count` elements of `elem_size` bytes each, sized exactly.
 *
 * Returns nullptr for count == 0 — nothing to allocate — so callers must
 * treat nullptr as "empty", not as failure; there is no failure return,
 * since both an unrepresentable size and an out-of-memory condition end
 * the process. That is a deliberate simplification for this library's
 * use, and is documented in c/README.md.
 *
 * The count * elem_size guard is the point of the function: `count` is
 * routinely derived from input (`int n = morfo_read(int); morfo_read_n_alloc(int, n);`),
 * and size_t multiplication wraps silently, so an unguarded malloc can
 * return a small block that the caller then fills with `count` elements.
 */
static inline void *morfo_alloc_exact(size_t count, size_t elem_size) {
    if (count == 0) {
        return nullptr;
    }

    if (count > SIZE_MAX / elem_size) {
        fprintf(stderr, "morfo: allocation of %zu x %zu bytes is not representable\n", count,
                elem_size);
        exit(EXIT_FAILURE);
    }

    void *p = malloc(count * elem_size);
    if (!p) {
        fprintf(stderr, "morfo: out of memory\n");
        exit(EXIT_FAILURE);
    }
    return p;
}

#endif
