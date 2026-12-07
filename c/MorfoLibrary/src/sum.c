#include "morfo/sum.h"

#include <assert.h>
#include <math.h>

long long morfo_sum_int(const int *v, size_t n) {
    assert(n == 0 || v != nullptr);
    long long total = 0;
    for (size_t i = 0; i < n; i++) {
        total += v[i];
    }
    return total;
}

long long morfo_sum_long(const long *v, size_t n) {
    assert(n == 0 || v != nullptr);
    long long total = 0;
    for (size_t i = 0; i < n; i++) {
        total += v[i];
    }
    return total;
}

long long morfo_sum_longlong(const long long *v, size_t n) {
    assert(n == 0 || v != nullptr);
    long long total = 0;
    for (size_t i = 0; i < n; i++) {
        total += v[i];
    }
    return total;
}

/* The true sum as non-overlapping doubles (Shewchuk's expansion, the method
 * of Python's math.fsum). Non-overlapping doubles cannot outnumber the bit
 * positions a double reaches, so a fixed array holds them and nothing is
 * allocated. */
enum { MAX_PARTIALS = 2100 };

typedef struct {
    double partials[MAX_PARTIALS];
    size_t count;
    double special;
    bool has_special;
} exact_sum;

static double magnitude(double x) {
    return x < 0.0 ? -x : x;
}

static void exact_add(exact_sum *s, double x) {
    if (s->has_special) {
        s->special += x;
        return;
    }
    if (!isfinite(x)) {
        s->special = x;
        s->has_special = true;
        return;
    }
    size_t kept = 0;
    for (size_t j = 0; j < s->count; j++) {
        double y = s->partials[j];
        if (magnitude(x) < magnitude(y)) {
            double t = x;
            x = y;
            y = t;
        }
        double hi = x + y;
        if (!isfinite(hi)) {
            s->special = hi;
            s->has_special = true;
            return;
        }
        double lo = y - (hi - x);
        if (lo != 0.0) {
            s->partials[kept++] = lo;
        }
        x = hi;
    }
    s->partials[kept] = x;
    s->count = kept + 1;
}

static double exact_round(const exact_sum *s) {
    if (s->has_special) {
        return s->special;
    }
    size_t n = s->count;
    if (n == 0) {
        return 0.0;
    }
    double hi = s->partials[--n];
    double lo = 0.0;
    while (n > 0) {
        double x = hi;
        double y = s->partials[--n];
        hi = x + y;
        lo = y - (hi - x);
        if (lo != 0.0) {
            break;
        }
    }
    /* Rounding hi found a tie, and what lies below it breaks the tie. */
    if (n > 0 && ((lo < 0.0 && s->partials[n - 1] < 0.0) ||
                  (lo > 0.0 && s->partials[n - 1] > 0.0))) {
        double y = lo * 2.0;
        double x = hi + y;
        if (y == x - hi) {
            hi = x;
        }
    }
    return hi;
}

double morfo_sum_double(const double *v, size_t n) {
    assert(n == 0 || v != nullptr);
    exact_sum s = {.count = 0, .has_special = false};
    for (size_t i = 0; i < n; i++) {
        exact_add(&s, v[i]);
    }
    return exact_round(&s);
}

double morfo_sum_float(const float *v, size_t n) {
    assert(n == 0 || v != nullptr);
    exact_sum s = {.count = 0, .has_special = false};
    for (size_t i = 0; i < n; i++) {
        exact_add(&s, v[i]);
    }
    return exact_round(&s);
}
