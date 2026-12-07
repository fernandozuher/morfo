#include "morfo/read.h"
#include "alloc.h"
#include "parse.h"
#include "tokenizer.h"

#include <assert.h>
#include <stdlib.h>

int morfo_read_int(void) {
    morfo_token token;
    morfo_token_read(&token);
    int value = morfo_parse_int(token.text);
    morfo_token_free(&token);
    return value;
}

long morfo_read_long(void) {
    morfo_token token;
    morfo_token_read(&token);
    long value = morfo_parse_long(token.text);
    morfo_token_free(&token);
    return value;
}

long long morfo_read_longlong(void) {
    morfo_token token;
    morfo_token_read(&token);
    long long value = morfo_parse_longlong(token.text);
    morfo_token_free(&token);
    return value;
}

double morfo_read_double(void) {
    morfo_token token;
    morfo_token_read(&token);
    double value = morfo_parse_double(token.text);
    morfo_token_free(&token);
    return value;
}

float morfo_read_float(void) {
    morfo_token token;
    morfo_token_read(&token);
    float value = morfo_parse_float(token.text);
    morfo_token_free(&token);
    return value;
}

char *morfo_read_string(void) {
    return morfo_next_token();
}

void morfo_read_n_int(int *out, size_t n) {
    assert(n == 0 || out != nullptr);
    assert(n <= MORFO_MAX_ELEMENTS);
    for (size_t i = 0; i < n; i++) {
        out[i] = morfo_read_int();
    }
}

void morfo_read_n_long(long *out, size_t n) {
    assert(n == 0 || out != nullptr);
    assert(n <= MORFO_MAX_ELEMENTS);
    for (size_t i = 0; i < n; i++) {
        out[i] = morfo_read_long();
    }
}

void morfo_read_n_longlong(long long *out, size_t n) {
    assert(n == 0 || out != nullptr);
    assert(n <= MORFO_MAX_ELEMENTS);
    for (size_t i = 0; i < n; i++) {
        out[i] = morfo_read_longlong();
    }
}

void morfo_read_n_double(double *out, size_t n) {
    assert(n == 0 || out != nullptr);
    assert(n <= MORFO_MAX_ELEMENTS);
    for (size_t i = 0; i < n; i++) {
        out[i] = morfo_read_double();
    }
}

void morfo_read_n_float(float *out, size_t n) {
    assert(n == 0 || out != nullptr);
    assert(n <= MORFO_MAX_ELEMENTS);
    for (size_t i = 0; i < n; i++) {
        out[i] = morfo_read_float();
    }
}

int *morfo_read_n_alloc_int(size_t n) {
    int *out = morfo_alloc_exact(n, sizeof(int));
    morfo_read_n_int(out, n);
    return out;
}

long *morfo_read_n_alloc_long(size_t n) {
    long *out = morfo_alloc_exact(n, sizeof(long));
    morfo_read_n_long(out, n);
    return out;
}

long long *morfo_read_n_alloc_longlong(size_t n) {
    long long *out = morfo_alloc_exact(n, sizeof(long long));
    morfo_read_n_longlong(out, n);
    return out;
}

double *morfo_read_n_alloc_double(size_t n) {
    double *out = morfo_alloc_exact(n, sizeof(double));
    morfo_read_n_double(out, n);
    return out;
}

float *morfo_read_n_alloc_float(size_t n) {
    float *out = morfo_alloc_exact(n, sizeof(float));
    morfo_read_n_float(out, n);
    return out;
}
