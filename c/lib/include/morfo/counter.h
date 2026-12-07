#ifndef MORFO_COUNTER_H
#define MORFO_COUNTER_H

#include <stddef.h>

/*
 * The frequency of every distinct value in the first `n` of `v`, as a
 * freshly allocated array of {value, count} entries **sorted by value**,
 * with the number of entries written through `out_len`. An empty array
 * gives 0 entries and a nullptr pointer, the same "nullptr means empty, not
 * failure" morfo_readln uses. `v` is never written to.
 *
 * **The caller frees the returned array** — one free() of the pointer
 * this hands back, exactly like morfo_read_n_alloc and morfo_readln.
 *
 * A sorted array rather than a hash map, which is why this port has the
 * function at all: C ships no hash table, and writing one is a data
 * structure, a larger commitment than the rest of the port makes.
 * Sorting a copy and run-length encoding it needs neither — the whole
 * implementation is qsort plus one pass — and it hands back something
 * with a property a map does not have: the entries are in order, so
 * printing them is a loop, and reaching one is a binary search.
 * morfo_counter_get below is that search, and morfo_lower_bound is the
 * same step for a caller doing their own.
 *
 * The trade against a hash map is the build: O(n log n) instead of O(n),
 * with two allocations of which one (the sorted copy) is freed before
 * this returns. For the input sizes this library is written for that is
 * not the cost that matters, and it buys ordered output.
 *
 * There is one struct per scalar arm rather than one struct with a union
 * value, so that `entry.value` is the element's own type and needs no
 * tag to read: a union would put the type back in the caller's hands at
 * every access, which is the thing _Generic is here to take away.
 *
 * The float arms carry C's own equality, so a NaN equals nothing, itself
 * included: each NaN in the input becomes an entry of its own, and where
 * it sorts is unspecified.
 *
 * Prefer the morfo_counter(v, n, &len) macro below over calling these
 * directly.
 */
typedef struct {
    int value;
    size_t count;
} morfo_counter_entry_int;

typedef struct {
    long value;
    size_t count;
} morfo_counter_entry_long;

typedef struct {
    long long value;
    size_t count;
} morfo_counter_entry_longlong;

typedef struct {
    double value;
    size_t count;
} morfo_counter_entry_double;

typedef struct {
    float value;
    size_t count;
} morfo_counter_entry_float;

typedef struct {
    char value;
    size_t count;
} morfo_counter_entry_char;

[[nodiscard]] morfo_counter_entry_int *morfo_counter_int(const int *v, size_t n, size_t *out_len);
[[nodiscard]] morfo_counter_entry_long *morfo_counter_long(const long *v, size_t n, size_t *out_len);
[[nodiscard]] morfo_counter_entry_longlong *morfo_counter_longlong(const long long *v, size_t n,
                                                     size_t *out_len);
[[nodiscard]] morfo_counter_entry_double *morfo_counter_double(const double *v, size_t n, size_t *out_len);
[[nodiscard]] morfo_counter_entry_float *morfo_counter_float(const float *v, size_t n, size_t *out_len);
[[nodiscard]] morfo_counter_entry_char *morfo_counter_char(const char *v, size_t n, size_t *out_len);

/*
 * Dispatches on the pointer type of `v`, which carries the element type
 * and with it the entry type the call returns:
 *
 *   size_t n;
 *   int *arr = morfo_readln(int, &n);
 *
 *   size_t distinct;
 *   morfo_counter_entry_int *tally = morfo_counter(arr, n, &distinct);
 *   for (size_t i = 0; i < distinct; i++) {
 *       printf("%d appears %zu times\n", tally[i].value, tally[i].count);
 *   }
 *   free(tally);
 *
 * Every type is listed twice, once as `T *` and once as `const T *`, so
 * that counting a const array compiles.
 */
#define morfo_counter(v, n, out_len) \
    (_Generic((v), \
        int *: morfo_counter_int, \
        const int *: morfo_counter_int, \
        long *: morfo_counter_long, \
        const long *: morfo_counter_long, \
        long long *: morfo_counter_longlong, \
        const long long *: morfo_counter_longlong, \
        double *: morfo_counter_double, \
        const double *: morfo_counter_double, \
        float *: morfo_counter_float, \
        const float *: morfo_counter_float, \
        char *: morfo_counter_char, \
        const char *: morfo_counter_char \
    )((v), (n), (out_len)))

/*
 * The count recorded for one value, or 0 when the value is absent — the
 * lookup a hash map would have given, over the sorted entries instead.
 * O(log len), the same binary search morfo_lower_bound runs, which a
 * caller wanting the position rather than the count can run themselves
 * once the entries' values are to hand.
 *
 * `entries` must be what morfo_counter returned, still in its order.
 */
size_t morfo_counter_get_int(const morfo_counter_entry_int *entries, size_t len, int value);
size_t morfo_counter_get_long(const morfo_counter_entry_long *entries, size_t len, long value);
size_t morfo_counter_get_longlong(const morfo_counter_entry_longlong *entries, size_t len,
                                  long long value);
size_t morfo_counter_get_double(const morfo_counter_entry_double *entries, size_t len,
                                double value);
size_t morfo_counter_get_float(const morfo_counter_entry_float *entries, size_t len, float value);
size_t morfo_counter_get_char(const morfo_counter_entry_char *entries, size_t len, char value);

/*
 * Dispatches on the pointer type of `entries`:
 *
 *   size_t sevens = morfo_counter_get(tally, distinct, 7);
 */
#define morfo_counter_get(entries, len, value) \
    (_Generic((entries), \
        morfo_counter_entry_int *: morfo_counter_get_int, \
        const morfo_counter_entry_int *: morfo_counter_get_int, \
        morfo_counter_entry_long *: morfo_counter_get_long, \
        const morfo_counter_entry_long *: morfo_counter_get_long, \
        morfo_counter_entry_longlong *: morfo_counter_get_longlong, \
        const morfo_counter_entry_longlong *: morfo_counter_get_longlong, \
        morfo_counter_entry_double *: morfo_counter_get_double, \
        const morfo_counter_entry_double *: morfo_counter_get_double, \
        morfo_counter_entry_float *: morfo_counter_get_float, \
        const morfo_counter_entry_float *: morfo_counter_get_float, \
        morfo_counter_entry_char *: morfo_counter_get_char, \
        const morfo_counter_entry_char *: morfo_counter_get_char \
    )((entries), (len), (value)))

#endif
