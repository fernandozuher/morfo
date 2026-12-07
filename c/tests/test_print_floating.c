/*
 * A double or a float is printed as the shortest decimal text that reads
 * back as the same value, with no exponent (docs/modules/io-output.md).
 * "%g" keeps six significant digits, so 1234567.0 came out as 1.23457e+06:
 * another number.
 */
#include <float.h>
#include <math.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include "morfo_test.h"

#include "morfo/print.h"

/* The body must not call CHECK while stdout is redirected to the file. */
static char *captured_output(void (*body)()) {
    FILE *captured = tmpfile();
    fflush(stdout);
    const int saved = dup(STDOUT_FILENO);
    dup2(fileno(captured), STDOUT_FILENO);
    body();
    fflush(stdout);
    dup2(saved, STDOUT_FILENO);
    close(saved);
    const long size = ftell(captured);
    rewind(captured);
    char *text = malloc((size_t) size + 1);
    const size_t got = fread(text, 1, (size_t) size, captured);
    text[got] = '\0';
    fclose(captured);
    return text;
}

static void print_the_cases() {
    const double lost[] = {1234567.0, 123456789.125};
    const double shortest[] = {0.1, 0.1 + 0.2, 1.0 / 3.0};
    const double plain[] = {1.5, 2.0, -3.0, 100.0};
    const float narrow[] = {0.1f, 16777216.0f, 2.5e-5f};
    const double no_exponent[] = {1e21, 1e-7, 1e22};
    const double past_2_to_53[] = {1e23, 123456789012345680000.0};
    const float largest[] = {FLT_MAX};
    const float subnormal[] = {FLT_TRUE_MIN, 3.0f * FLT_TRUE_MIN};
    const double not_digits[] = {-0.0, INFINITY, -INFINITY};
    const double not_a_number[] = {NAN};
    morfo_print(lost, 2);
    morfo_println(lost, 2);
    morfo_print(shortest, 3);
    morfo_print(plain, 4);
    morfo_print(narrow, 3);
    morfo_println(narrow, 3);
    morfo_print_sep(no_exponent, 3, ", ");
    morfo_print(past_2_to_53, 2);
    morfo_print(largest, 1);
    morfo_println(subnormal, 2);
    morfo_print(not_digits, 3);
    morfo_print(not_a_number, 1);
}

static void test_the_cases() {
    static const char expected[] =
        "1234567 123456789.125\n"
        "1234567\n123456789.125\n"
        "0.1 0.30000000000000004 0.3333333333333333\n"
        "1.5 2 -3 100\n"
        "0.1 16777216 0.000025\n"
        "0.1\n16777216\n0.000025\n"
        "1000000000000000000000, 0.0000001, 10000000000000000000000\n"
        /* Past 2^53 a double is an integer, and its own digits are the
         * shortest text there is for it: 1e23 is not a double. */
        "99999999999999991611392 123456789012345683968\n"
        "340282346638528859811704183484516925440\n"
        /* A subnormal has few bits, and one digit tells it from the next. */
        "0.000000000000000000000000000000000000000000001\n"
        "0.000000000000000000000000000000000000000000004\n"
        "-0 inf -inf\n"
        "nan\n";
    char *text = captured_output(print_the_cases);
    CHECK(strcmp(text, expected) == 0);
    if (strcmp(text, expected) != 0) {
        fprintf(stderr, "printed:\n%s", text);
    }
    free(text);
}

/* The edges of each type, then bit patterns from a fixed generator. */
enum { EDGES = 16, VALUES = 4000 };
static double doubles[VALUES];
static float floats[VALUES];

static uint64_t next_bits(uint64_t *state) {
    *state ^= *state << 13;
    *state ^= *state >> 7;
    *state ^= *state << 17;
    return *state;
}

static void fill_the_values() {
    const double double_edges[EDGES / 2] = {DBL_MAX, DBL_MIN, DBL_TRUE_MIN, DBL_EPSILON,
        nextafter(DBL_MIN, 0.0), nextafter(1.0, 2.0), 0x1p53, 0.0};
    const float float_edges[EDGES / 2] = {FLT_MAX, FLT_MIN, FLT_TRUE_MIN, FLT_EPSILON,
        nextafterf(FLT_MIN, 0.0f), nextafterf(1.0f, 2.0f), 0x1p24f, 0.0f};
    for (size_t i = 0; i < EDGES / 2; i++) {
        doubles[2 * i] = double_edges[i];
        doubles[2 * i + 1] = -double_edges[i];
        floats[2 * i] = float_edges[i];
        floats[2 * i + 1] = -float_edges[i];
    }
    uint64_t state = 20261205;
    for (size_t i = EDGES; i < VALUES; i++) {
        /* Every power of two first: there the gap below is half the gap
         * above, which is where a shortest text is easiest to miss. */
        const size_t power = i - EDGES;
        do {
            const uint64_t bits = next_bits(&state);
            memcpy(&doubles[i], &bits, sizeof bits);
            if (power < 2098) {
                doubles[i] = ldexp(1.0, (int) power - 1074);
            }
        } while (!isfinite(doubles[i]));
        do {
            const uint32_t bits = (uint32_t) next_bits(&state);
            memcpy(&floats[i], &bits, sizeof bits);
            if (power < 277) {
                floats[i] = ldexpf(1.0f, (int) power - 149);
            }
        } while (!isfinite(floats[i]));
    }
}

static void println_the_doubles() { morfo_println(doubles, VALUES); }
static void println_the_floats() { morfo_println(floats, VALUES); }

/* One line per value, none with an exponent, each reading back bit for bit. */
static void test_every_value_reads_back() {
    fill_the_values();
    char *text = captured_output(println_the_doubles);
    char *line = text;
    size_t wrong = 0;
    for (size_t i = 0; i < VALUES; i++) {
        char *end;
        const double parsed = strtod(line, &end);
        const size_t length = (size_t) (end - line);
        wrong += *end != '\n' || memchr(line, 'e', length) != nullptr ||
                 memcmp(&parsed, &doubles[i], sizeof parsed) != 0;
        line = *end == '\n' ? end + 1 : end;
    }
    CHECK(wrong == 0);
    CHECK(*line == '\0');
    free(text);

    text = captured_output(println_the_floats);
    line = text;
    wrong = 0;
    for (size_t i = 0; i < VALUES; i++) {
        char *end;
        const float parsed = strtof(line, &end);
        const size_t length = (size_t) (end - line);
        wrong += *end != '\n' || memchr(line, 'e', length) != nullptr ||
                 memcmp(&parsed, &floats[i], sizeof parsed) != 0;
        line = *end == '\n' ? end + 1 : end;
    }
    CHECK(wrong == 0);
    CHECK(*line == '\0');
    free(text);
}

int main() {
    test_the_cases();
    test_every_value_reads_back();
    return morfo_test_report();
}
