#ifndef MORFO_CHOICE_H
#define MORFO_CHOICE_H

#include <stddef.h>

/*
 * One of the first `n` values of `v`, every position equally likely, and
 * `v` is never written to. **Precondition: n > 0**, asserted in debug
 * builds and undefined otherwise, as morfo_max is on an empty array:
 * there is no element to return, and no value the result could take to
 * say so. O(1) expected, no allocation.
 *
 * The randomness is the host's own rand(), with morfo_shuffle's caveats:
 * unseeded unless the caller has called srand(), and **not** for anywhere
 * unpredictability matters.
 *
 * What this has over `v[rand() % n]` is the draw: that favours the low
 * positions whenever RAND_MAX + 1 is not a multiple of `n`, and cannot
 * reach past RAND_MAX, which is 32767 on some platforms. morfo draws by
 * rejection, combining rand() calls where one cannot cover `n`, as
 * morfo_shuffle does.
 *
 * Prefer the morfo_choice(v, n) macro below over calling these directly.
 */
int morfo_choice_int(const int *v, size_t n);
long morfo_choice_long(const long *v, size_t n);
long long morfo_choice_longlong(const long long *v, size_t n);
double morfo_choice_double(const double *v, size_t n);
float morfo_choice_float(const float *v, size_t n);
char morfo_choice_char(const char *v, size_t n);

/*
 * Dispatches on the pointer type of `v`, which carries the element type
 * and with it the type returned:
 *
 *   int arr[] = {3, 1, 2};
 *   int x = morfo_choice(arr, 3);
 *
 * Every type is listed twice, once as `T *` and once as `const T *`, so
 * that choosing from a const array compiles.
 */
#define morfo_choice(v, n) \
    (_Generic((v), \
        int *: morfo_choice_int, \
        const int *: morfo_choice_int, \
        long *: morfo_choice_long, \
        const long *: morfo_choice_long, \
        long long *: morfo_choice_longlong, \
        const long long *: morfo_choice_longlong, \
        double *: morfo_choice_double, \
        const double *: morfo_choice_double, \
        float *: morfo_choice_float, \
        const float *: morfo_choice_float, \
        char *: morfo_choice_char, \
        const char *: morfo_choice_char \
    )((v), (n)))

#endif
