#include "morfo/sample.h"

#include <assert.h>

#include "random.h"

/* Knuth's selection sampling: at each element, take it with probability
 * (still needed) / (still to come). The two counters are exact, so the
 * loop ends with exactly `k` taken and every subset equally likely —
 * without a second array to draw indices into, which is what a
 * partial shuffle would need and what the caller would then have to
 * free. */
#define MORFO_SAMPLE_DEFINE(suffix, T) \
    void morfo_sample_##suffix(const T *v, size_t n, T *out, size_t k) { \
        assert(n == 0 || v != nullptr); \
        assert(k == 0 || out != nullptr); \
        assert(k <= n && "morfo_sample: k is larger than the array"); \
        size_t taken = 0; \
        for (size_t i = 0; i < n && taken < k; i++) { \
            if (morfo_random_below_(n - i) < k - taken) { \
                out[taken] = v[i]; \
                taken++; \
            } \
        } \
    }

MORFO_SAMPLE_DEFINE(int, int)
MORFO_SAMPLE_DEFINE(long, long)
MORFO_SAMPLE_DEFINE(longlong, long long)
MORFO_SAMPLE_DEFINE(double, double)
MORFO_SAMPLE_DEFINE(float, float)
MORFO_SAMPLE_DEFINE(char, char)
