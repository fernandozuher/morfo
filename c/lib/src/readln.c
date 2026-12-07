#include "morfo/readln.h"
#include "alloc.h"
#include "parse.h"
#include "tokenizer.h"

#include <assert.h>
#include <ctype.h>
#include <stdlib.h>
#include <string.h>

/*
 * Counts the whitespace-delimited tokens in `line` without modifying it, so
 * the output array is allocated once, at its size.
 */
static size_t count_tokens(const char *line) {
    size_t count = 0;
    const char *p = line;

    while (*p != '\0') {
        while (*p != '\0' && isspace((unsigned char)*p)) {
            p++;
        }
        if (*p == '\0') {
            break;
        }

        count++;

        while (*p != '\0' && !isspace((unsigned char)*p)) {
            p++;
        }
    }

    return count;
}

/*
 * The next token of the line at `*rest`, null-terminated where it lies, and
 * `*rest` moved past it. To be called as many times as count_tokens said.
 */
static char *next_in_line(char **rest) {
    char *p = *rest;
    while (isspace((unsigned char)*p)) {
        p++;
    }
    char *token = p;
    while (*p != '\0' && !isspace((unsigned char)*p)) {
        p++;
    }
    if (*p != '\0') {
        *p++ = '\0';
    }
    *rest = p;
    return token;
}

int *morfo_readln_int(size_t *out_len) {
    assert(out_len != nullptr);
    char *line = morfo_next_line();
    size_t n = count_tokens(line);

    int *out = morfo_alloc_exact(n, sizeof(int));
    char *rest = line;
    for (size_t i = 0; i < n; i++) {
        out[i] = morfo_parse_int(next_in_line(&rest));
    }

    free(line);
    *out_len = n;
    return out;
}

long *morfo_readln_long(size_t *out_len) {
    assert(out_len != nullptr);
    char *line = morfo_next_line();
    size_t n = count_tokens(line);

    long *out = morfo_alloc_exact(n, sizeof(long));
    char *rest = line;
    for (size_t i = 0; i < n; i++) {
        out[i] = morfo_parse_long(next_in_line(&rest));
    }

    free(line);
    *out_len = n;
    return out;
}

long long *morfo_readln_longlong(size_t *out_len) {
    assert(out_len != nullptr);
    char *line = morfo_next_line();
    size_t n = count_tokens(line);

    long long *out = morfo_alloc_exact(n, sizeof(long long));
    char *rest = line;
    for (size_t i = 0; i < n; i++) {
        out[i] = morfo_parse_longlong(next_in_line(&rest));
    }

    free(line);
    *out_len = n;
    return out;
}

double *morfo_readln_double(size_t *out_len) {
    assert(out_len != nullptr);
    char *line = morfo_next_line();
    size_t n = count_tokens(line);

    double *out = morfo_alloc_exact(n, sizeof(double));
    char *rest = line;
    for (size_t i = 0; i < n; i++) {
        out[i] = morfo_parse_double(next_in_line(&rest));
    }

    free(line);
    *out_len = n;
    return out;
}

float *morfo_readln_float(size_t *out_len) {
    assert(out_len != nullptr);
    char *line = morfo_next_line();
    size_t n = count_tokens(line);

    float *out = morfo_alloc_exact(n, sizeof(float));
    char *rest = line;
    for (size_t i = 0; i < n; i++) {
        out[i] = morfo_parse_float(next_in_line(&rest));
    }

    free(line);
    *out_len = n;
    return out;
}

char **morfo_readln_string(size_t *out_len) {
    assert(out_len != nullptr);
    char *line = morfo_next_line();
    size_t n = count_tokens(line);

    char **out = morfo_alloc_exact(n, sizeof(char *));
    char *rest = line;
    for (size_t i = 0; i < n; i++) {
        const char *token = next_in_line(&rest);
        size_t size = strlen(token) + 1;
        out[i] = morfo_alloc_exact(size, 1);
        memcpy(out[i], token, size);
    }

    free(line);
    *out_len = n;
    return out;
}
