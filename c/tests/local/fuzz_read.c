/*
 * Target of fuzz_read.py: reads stdin with the operations named, one letter
 * each, in argv[1], and prints what they return. A token that does not parse
 * and an empty stream end the process with status 1 and a message; anything
 * else is a bug for the driver to catch.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "morfo/io.h"

static void print_doubles(const double *v, size_t n) {
    for (size_t i = 0; i < n; i++) {
        printf("%g ", v[i]);
    }
    putchar('\n');
}

int main(int argc, char **argv) {
    if (argc < 2) {
        return 2;
    }
    for (const char *op = argv[1]; *op != '\0'; op++) {
        switch (*op) {
        case 'i': printf("%d\n", morfo_read(int)); break;
        case 'l': printf("%ld\n", morfo_read(long)); break;
        case 'L': printf("%lld\n", morfo_read(long long)); break;
        case 'd': printf("%g\n", morfo_read(double)); break;
        case 'f': printf("%g\n", (double)morfo_read(float)); break;
        case 's': {
            char *text = morfo_read(char *);
            printf("%zu\n", strlen(text));
            free(text);
            break;
        }
        case 'n': {
            int out[3];
            morfo_read_n(out, 3);
            printf("%d %d %d\n", out[0], out[1], out[2]);
            break;
        }
        case 'a': {
            double *out = morfo_read_n_alloc(double, 3);
            print_doubles(out, 3);
            free(out);
            break;
        }
        case 'r': {
            size_t n;
            int *line = morfo_readln(int, &n);
            printf("%zu\n", n);
            free(line);
            break;
        }
        case 'R': {
            size_t n;
            double *line = morfo_readln(double, &n);
            print_doubles(line, n);
            free(line);
            break;
        }
        case 'k': morfo_skip_input(); break;
        case 'K': morfo_skip_input_n(2); break;
        case 'S': morfo_skip_input_ln(); break;
        case 'm': {
            int a;
            long b;
            double c;
            float d;
            long long e;
            char *f;
            morfo_read_many(&a, &b, &c, &d, &e, &f);
            printf("%d %ld %g %g %lld %zu\n", a, b, c, (double)d, e, strlen(f));
            free(f);
            break;
        }
        default: return 2;
        }
    }
    return 0;
}
