#ifndef MORFO_PARTITION_H
#define MORFO_PARTITION_H

#include <stddef.h>

/*
 * Rearranges the first `n` values of `v` so that the ones satisfying
 * `pred` come first, and returns how many there are: the kept group is
 * v[0 .. result) and the rest is v[result .. n). An empty array keeps 0.
 *
 * In place, because C has no pair to hand back and no second array to
 * allocate for the caller to free — the split index is the whole answer,
 * and the two groups are the two halves it names.
 *
 * **Stable in both groups**: each keeps the order it had in the input.
 * That is what makes this a partition a caller can use for anything
 * order-dependent, and it is why this is not std::partition's swap
 * dance, which is faster and shuffles both groups. The implementation
 * partitions each half and rotates the middle, so `pred` is called
 * exactly once per element, O(n) times, with O(n log n) moves, O(log n)
 * of stack and no allocation.
 *
 * Prefer the morfo_partition(v, n, pred) macro below over calling these
 * directly.
 */
[[nodiscard]] size_t morfo_partition_int(int *v, size_t n, bool (*pred)(int));
[[nodiscard]] size_t morfo_partition_long(long *v, size_t n, bool (*pred)(long));
[[nodiscard]] size_t morfo_partition_longlong(long long *v, size_t n, bool (*pred)(long long));
[[nodiscard]] size_t morfo_partition_double(double *v, size_t n, bool (*pred)(double));
[[nodiscard]] size_t morfo_partition_float(float *v, size_t n, bool (*pred)(float));
[[nodiscard]] size_t morfo_partition_char(char *v, size_t n, bool (*pred)(char));

/*
 * Dispatches on the pointer type of `v`, which carries the element type.
 * No const arms — partitioning writes to `v`, same as morfo_sort.
 *
 *   static bool positive(int x) { return x > 0; }
 *   ...
 *   size_t n;
 *   int *arr = morfo_readln(int, &n);
 *   size_t kept = morfo_partition(arr, n, positive);
 *   morfo_println(arr, kept);
 *   morfo_println(arr + kept, n - kept);
 */
#define morfo_partition(v, n, pred) \
    (_Generic((v), \
        int *: morfo_partition_int, \
        long *: morfo_partition_long, \
        long long *: morfo_partition_longlong, \
        double *: morfo_partition_double, \
        float *: morfo_partition_float, \
        char *: morfo_partition_char \
    )((v), (n), (pred)))

#endif
