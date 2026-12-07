/* Runs the operations of a fixture (tests/shared/io_fixtures.py) through morfo's readers. */
#include "morfo/io.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void print_ints(const int *v, size_t n) {
    putchar('[');
    for (size_t i = 0; i < n; i++) printf(i ? ",%d" : "%d", v[i]);
    puts("]");
}

static void print_string(const char *s) {
    putchar('"');
    for (const char *p = s; *p; p++) {
        unsigned char c = (unsigned char)*p;
        if (strchr("%\",[]{}:", c) != nullptr || c < 0x20 || c == 0x7F) {
            printf("%%%02X", c);
        } else {
            putchar(c);
        }
    }
    putchar('"');
}

int main(int argc, char **argv) {
    for (int i = 1; i < argc; i++) {
        const char *op = argv[i];
        if (strcmp(op, "int") == 0) {
            printf("%d\n", morfo_read(int));
        } else if (strcmp(op, "long") == 0) {
            printf("%lld\n", morfo_read(long long));
        } else if (strcmp(op, "float") == 0) {
            printf("~%.17g\n", morfo_read(double));
        } else if (strcmp(op, "str") == 0) {
            char *s = morfo_read(char *);
            print_string(s);
            putchar('\n');
            free(s);
        } else if (strncmp(op, "ints:", 5) == 0) {
            size_t n = (size_t)strtoull(op + 5, nullptr, 10);
            int *v = morfo_read_n_alloc(int, n);
            print_ints(v, n);
            free(v);
        } else if (strcmp(op, "ln_ints") == 0) {
            size_t n;
            int *v = morfo_readln(int, &n);
            print_ints(v, n);
            free(v);
        } else if (strcmp(op, "ln_strs") == 0) {
            size_t n;
            char **v = morfo_readln(char *, &n);
            putchar('[');
            for (size_t j = 0; j < n; j++) {
                if (j) putchar(',');
                print_string(v[j]);
                free(v[j]);
            }
            puts("]");
            free(v);
        } else if (strcmp(op, "skip") == 0) {
            morfo_skip_input();
        } else if (strncmp(op, "skip_n:", 7) == 0) {
            morfo_skip_input_n((size_t)strtoull(op + 7, nullptr, 10));
        } else if (strcmp(op, "skip_ln") == 0) {
            morfo_skip_input_ln();
        }
        fflush(stdout);
    }
    return 0;
}
