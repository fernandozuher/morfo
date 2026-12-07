#include "morfo/count.h"

#include <assert.h>

size_t morfo_count_int(const int *v, size_t n, int target) {
    assert(n == 0 || v != nullptr);
    size_t count = 0;
    for (size_t i = 0; i < n; i++) {
        if (v[i] == target) {
            count++;
        }
    }
    return count;
}

size_t morfo_count_long(const long *v, size_t n, long target) {
    assert(n == 0 || v != nullptr);
    size_t count = 0;
    for (size_t i = 0; i < n; i++) {
        if (v[i] == target) {
            count++;
        }
    }
    return count;
}

size_t morfo_count_longlong(const long long *v, size_t n, long long target) {
    assert(n == 0 || v != nullptr);
    size_t count = 0;
    for (size_t i = 0; i < n; i++) {
        if (v[i] == target) {
            count++;
        }
    }
    return count;
}

size_t morfo_count_double(const double *v, size_t n, double target) {
    assert(n == 0 || v != nullptr);
    size_t count = 0;
    for (size_t i = 0; i < n; i++) {
        if (v[i] == target) {
            count++;
        }
    }
    return count;
}

size_t morfo_count_float(const float *v, size_t n, float target) {
    assert(n == 0 || v != nullptr);
    size_t count = 0;
    for (size_t i = 0; i < n; i++) {
        if (v[i] == target) {
            count++;
        }
    }
    return count;
}

size_t morfo_count_char(const char *v, size_t n, char target) {
    assert(n == 0 || v != nullptr);
    size_t count = 0;
    for (size_t i = 0; i < n; i++) {
        if (v[i] == target) {
            count++;
        }
    }
    return count;
}
