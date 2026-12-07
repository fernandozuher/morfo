#include "morfo/count_if.h"

#include <assert.h>

size_t morfo_count_if_int(const int *v, size_t n, bool (*pred)(int)) {
    assert(n == 0 || v != nullptr);
    assert(pred != nullptr);
    size_t count = 0;
    for (size_t i = 0; i < n; i++) {
        if (pred(v[i])) {
            count++;
        }
    }
    return count;
}

size_t morfo_count_if_long(const long *v, size_t n, bool (*pred)(long)) {
    assert(n == 0 || v != nullptr);
    assert(pred != nullptr);
    size_t count = 0;
    for (size_t i = 0; i < n; i++) {
        if (pred(v[i])) {
            count++;
        }
    }
    return count;
}

size_t morfo_count_if_longlong(const long long *v, size_t n, bool (*pred)(long long)) {
    assert(n == 0 || v != nullptr);
    assert(pred != nullptr);
    size_t count = 0;
    for (size_t i = 0; i < n; i++) {
        if (pred(v[i])) {
            count++;
        }
    }
    return count;
}

size_t morfo_count_if_double(const double *v, size_t n, bool (*pred)(double)) {
    assert(n == 0 || v != nullptr);
    assert(pred != nullptr);
    size_t count = 0;
    for (size_t i = 0; i < n; i++) {
        if (pred(v[i])) {
            count++;
        }
    }
    return count;
}

size_t morfo_count_if_float(const float *v, size_t n, bool (*pred)(float)) {
    assert(n == 0 || v != nullptr);
    assert(pred != nullptr);
    size_t count = 0;
    for (size_t i = 0; i < n; i++) {
        if (pred(v[i])) {
            count++;
        }
    }
    return count;
}

size_t morfo_count_if_char(const char *v, size_t n, bool (*pred)(char)) {
    assert(n == 0 || v != nullptr);
    assert(pred != nullptr);
    size_t count = 0;
    for (size_t i = 0; i < n; i++) {
        if (pred(v[i])) {
            count++;
        }
    }
    return count;
}
