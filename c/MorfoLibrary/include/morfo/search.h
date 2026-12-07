#ifndef MORFO_SEARCH_H
#define MORFO_SEARCH_H

#include <stddef.h>

/*
 * The index where the first `m` values of `sub` first occur inside the
 * first `n` of `v` as a contiguous run, or `n` when they do not occur at
 * all. An empty `sub` (m == 0) is found at 0, as every host's substring
 * search reports it, and a `sub` longer than `v` is never found. Neither
 * array is written to.
 *
 * Not found is `n` rather than -1: morfo's C results are size_t and a
 * negative index cannot be spelled in one. `n` is the past-the-end
 * answer, it compares cleanly against the length the caller already has,
 * and it is what C++ hands back as an iterator at the same point. The
 * other ports of this function say -1, following the strings.Index and
 * indexOf of their own hosts.
 *
 * A plain scan: O(n * m) comparisons worst case and no allocation, no
 * Boyer–Moore and no KMP, since preprocessing costs an allocation the
 * caller did not ask for. Comparison is C's own ==, so the float arms
 * never match a NaN, itself included.
 *
 * Prefer the morfo_search(v, n, sub, m) macro below over calling these
 * directly.
 */
size_t morfo_search_int(const int *v, size_t n, const int *sub, size_t m);
size_t morfo_search_long(const long *v, size_t n, const long *sub, size_t m);
size_t morfo_search_longlong(const long long *v, size_t n, const long long *sub, size_t m);
size_t morfo_search_double(const double *v, size_t n, const double *sub, size_t m);
size_t morfo_search_float(const float *v, size_t n, const float *sub, size_t m);
size_t morfo_search_char(const char *v, size_t n, const char *sub, size_t m);

/*
 * Dispatches on the pointer type of `v`, which carries the element type;
 * `sub` has to hold the same type:
 *
 *   size_t n, m;
 *   int *arr = morfo_readln(int, &n);
 *   int *pattern = morfo_readln(int, &m);
 *   size_t at = morfo_search(arr, n, pattern, m);
 *   if (at == n) { puts("absent"); }
 *
 * Every type is listed twice, once as `T *` and once as `const T *`, so
 * that searching a const array compiles.
 */
#define morfo_search(v, n, sub, m) \
    (_Generic((v), \
        int *: morfo_search_int, \
        const int *: morfo_search_int, \
        long *: morfo_search_long, \
        const long *: morfo_search_long, \
        long long *: morfo_search_longlong, \
        const long long *: morfo_search_longlong, \
        double *: morfo_search_double, \
        const double *: morfo_search_double, \
        float *: morfo_search_float, \
        const float *: morfo_search_float, \
        char *: morfo_search_char, \
        const char *: morfo_search_char \
    )((v), (n), (sub), (m)))

/*
 * This header doubles as the umbrella for the search module — the same
 * one-#include-instead-of-many role morfo/io.h, morfo/math.h and
 * morfo/collections.h play. It carries the includes rather than a
 * morfo/search.h of its own because the module and one of its five
 * functions share the name `search`, and the function is the one that
 * has to keep it. See docs/modules/search.md.
 */
#include "morfo/binary_search.h"
#include "morfo/lower_bound.h"
#include "morfo/mismatch.h"
#include "morfo/upper_bound.h"

#endif
