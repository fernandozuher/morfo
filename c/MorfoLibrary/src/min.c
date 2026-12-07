#include "morfo/min.h"

#include <assert.h>

int morfo_min_int(const int *v, size_t n) {
    assert(n > 0 && v != nullptr);
    int smallest = v[0];
    for (size_t i = 1; i < n; i++) {
        if (v[i] < smallest) {
            smallest = v[i];
        }
    }
    return smallest;
}

long morfo_min_long(const long *v, size_t n) {
    assert(n > 0 && v != nullptr);
    long smallest = v[0];
    for (size_t i = 1; i < n; i++) {
        if (v[i] < smallest) {
            smallest = v[i];
        }
    }
    return smallest;
}

long long morfo_min_longlong(const long long *v, size_t n) {
    assert(n > 0 && v != nullptr);
    long long smallest = v[0];
    for (size_t i = 1; i < n; i++) {
        if (v[i] < smallest) {
            smallest = v[i];
        }
    }
    return smallest;
}

double morfo_min_double(const double *v, size_t n) {
    assert(n > 0 && v != nullptr);
    double smallest = v[0];
    for (size_t i = 1; i < n; i++) {
        if (v[i] < smallest) {
            smallest = v[i];
        }
    }
    return smallest;
}

float morfo_min_float(const float *v, size_t n) {
    assert(n > 0 && v != nullptr);
    float smallest = v[0];
    for (size_t i = 1; i < n; i++) {
        if (v[i] < smallest) {
            smallest = v[i];
        }
    }
    return smallest;
}
