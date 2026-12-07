#include "morfo/max.h"

#include <assert.h>

int morfo_max_int(const int *v, size_t n) {
    assert(n > 0 && v != nullptr);
    int largest = v[0];
    for (size_t i = 1; i < n; i++) {
        if (v[i] > largest) {
            largest = v[i];
        }
    }
    return largest;
}

long morfo_max_long(const long *v, size_t n) {
    assert(n > 0 && v != nullptr);
    long largest = v[0];
    for (size_t i = 1; i < n; i++) {
        if (v[i] > largest) {
            largest = v[i];
        }
    }
    return largest;
}

long long morfo_max_longlong(const long long *v, size_t n) {
    assert(n > 0 && v != nullptr);
    long long largest = v[0];
    for (size_t i = 1; i < n; i++) {
        if (v[i] > largest) {
            largest = v[i];
        }
    }
    return largest;
}

double morfo_max_double(const double *v, size_t n) {
    assert(n > 0 && v != nullptr);
    double largest = v[0];
    for (size_t i = 1; i < n; i++) {
        if (v[i] > largest) {
            largest = v[i];
        }
    }
    return largest;
}

float morfo_max_float(const float *v, size_t n) {
    assert(n > 0 && v != nullptr);
    float largest = v[0];
    for (size_t i = 1; i < n; i++) {
        if (v[i] > largest) {
            largest = v[i];
        }
    }
    return largest;
}
