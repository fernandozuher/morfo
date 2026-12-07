/*
 * One pass through every _Generic arm of morfo/io.h, which the shared table
 * cannot reach. The input fixtures of step 4 (no final newline, CRLF, end of
 * input mid-read and so on) are tested through a real process elsewhere; this
 * only proves that each arm reaches its own conversion and output format.
 */
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include "morfo_arms.h"
#include "morfo_test.h"

#include "morfo/io.h"

static const char input_text[] =
    "7 800000000000 900000000000 1.5 2.5 word\n"
    "1 2 3 4 5 6 7 8 9 10\n"
    "1 2 3 4 5 6 7 8 9 10\n"
    "4 5\n"
    "4 5\n"
    "4 5\n"
    "4.5 5.5\n"
    "4.5 5.5\n"
    "  two words\t\n"
    "skip one two three and the rest of this line\n"
    "1 2 3 4.5 5.5 text\n"
    "11 22 33 44 55\n"
    "1 2 3 4 5 6 7 8 9 10 11 12 13 14 15 16 17 18 19 20 21 22 23 24 25 26 27 28 29 30\n";

static void redirect_stdin_to_file() {
    FILE *input = tmpfile();
    CHECK(input != nullptr);
    fwrite(input_text, 1, sizeof input_text - 1, input);
    fflush(input);
    rewind(input);
    dup2(fileno(input), STDIN_FILENO);
    fseek(stdin, 0, SEEK_SET);
}

static void test_reads() {
    static_assert(TYPE_IS(morfo_read(int), int));
    static_assert(TYPE_IS(morfo_read(long), long));
    static_assert(TYPE_IS(morfo_read(long long), long long));
    static_assert(TYPE_IS(morfo_read(double), double));
    static_assert(TYPE_IS(morfo_read(float), float));
    static_assert(TYPE_IS(morfo_read(char *), char *));

    CHECK(morfo_read(int) == 7);
    CHECK(morfo_read(long) == 800000000000L);
    CHECK(morfo_read(long long) == 900000000000LL);
    CHECK(morfo_read(double) == 1.5);
    CHECK(morfo_read(float) == 2.5f);
    char *word = morfo_read(char *);
    CHECK(strcmp(word, "word") == 0);
    free(word);

    int ints[2];
    long longs[2];
    long long llongs[2];
    double doubles[2];
    float floats[2];
    morfo_read_n(ints, 2);
    morfo_read_n(longs, 2);
    morfo_read_n(llongs, 2);
    morfo_read_n(doubles, 2);
    morfo_read_n(floats, 2);
    CHECK(ints[0] == 1 && ints[1] == 2);
    CHECK(longs[0] == 3 && longs[1] == 4);
    CHECK(llongs[0] == 5 && llongs[1] == 6);
    CHECK(doubles[0] == 7.0 && doubles[1] == 8.0);
    CHECK(floats[0] == 9.0f && floats[1] == 10.0f);

    int *alloc_i = morfo_read_n_alloc(int, 2);
    long *alloc_l = morfo_read_n_alloc(long, 2);
    long long *alloc_ll = morfo_read_n_alloc(long long, 2);
    double *alloc_d = morfo_read_n_alloc(double, 2);
    float *alloc_f = morfo_read_n_alloc(float, 2);
    CHECK(alloc_i[1] == 2 && alloc_l[1] == 4 && alloc_ll[1] == 6);
    CHECK(alloc_d[1] == 8.0 && alloc_f[1] == 10.0f);
    free(alloc_i);
    free(alloc_l);
    free(alloc_ll);
    free(alloc_d);
    free(alloc_f);
    CHECK(morfo_read_n_alloc(int, 0) == nullptr);

    size_t n;
    int *line_i = morfo_readln(int, &n);
    CHECK(n == 2 && line_i[1] == 5);
    free(line_i);
    long *line_l = morfo_readln(long, &n);
    CHECK(n == 2 && line_l[1] == 5);
    free(line_l);
    long long *line_ll = morfo_readln(long long, &n);
    CHECK(n == 2 && line_ll[1] == 5);
    free(line_ll);
    double *line_d = morfo_readln(double, &n);
    CHECK(n == 2 && line_d[1] == 5.5);
    free(line_d);
    float *line_f = morfo_readln(float, &n);
    CHECK(n == 2 && line_f[1] == 5.5f);
    free(line_f);
    /* A line of words: each a string of its own, to free before the array. */
    static_assert(TYPE_IS(morfo_readln(char *, &n), char **));
    char **line_s = morfo_readln(char *, &n);
    CHECK(n == 2 && strcmp(line_s[0], "two") == 0 && strcmp(line_s[1], "words") == 0);
    line_s[0][0] = 'T';
    CHECK(strcmp(line_s[0], "Two") == 0);
    for (size_t i = 0; i < n; i++) {
        free(line_s[i]);
    }
    free(line_s);

    morfo_skip_input();
    morfo_skip_input_n(2);
    morfo_skip_input_ln();

    int mixed_int;
    long mixed_long;
    long long mixed_llong;
    double mixed_double;
    float mixed_float;
    char *mixed_text;
    morfo_read_many(&mixed_int, &mixed_long, &mixed_llong, &mixed_double, &mixed_float, &mixed_text);
    CHECK(mixed_int == 1 && mixed_long == 2 && mixed_llong == 3);
    CHECK(mixed_double == 4.5 && mixed_float == 5.5f);
    CHECK(strcmp(mixed_text, "text") == 0);
    free(mixed_text);

    int a, b, c;
    morfo_read_many(&a, &b);
    CHECK(a == 11 && b == 22);
    morfo_read_many(&a, &b, &c);
    CHECK(a == 33 && b == 44 && c == 55);

    int v[8];
    morfo_read_many(&v[0], &v[1], &v[2], &v[3]);
    CHECK(v[0] == 1 && v[3] == 4);
    morfo_read_many(&v[0], &v[1], &v[2], &v[3], &v[4]);
    CHECK(v[0] == 5 && v[4] == 9);
    morfo_read_many(&v[0], &v[1], &v[2], &v[3], &v[4], &v[5]);
    CHECK(v[0] == 10 && v[5] == 15);
    morfo_read_many(&v[0], &v[1], &v[2], &v[3], &v[4], &v[5], &v[6]);
    CHECK(v[0] == 16 && v[6] == 22);
    morfo_read_many(&v[0], &v[1], &v[2], &v[3], &v[4], &v[5], &v[6], &v[7]);
    CHECK(v[0] == 23);
}

/* The body must not call CHECK while stdout is redirected to the file: the
 * final report goes to stdout and is not checked here. */
static void capture_output(void (*body)(), char *text, size_t room) {
    FILE *captured = tmpfile();
    fflush(stdout);
    const int saved = dup(STDOUT_FILENO);
    dup2(fileno(captured), STDOUT_FILENO);
    body();
    fflush(stdout);
    dup2(saved, STDOUT_FILENO);
    close(saved);
    rewind(captured);
    const size_t got = fread(text, 1, room - 1, captured);
    text[got] = '\0';
    fclose(captured);
}

static void print_arms() {
    int i[] = {1, 2};
    const int ci[] = {3};
    long l[] = {4, 5};
    const long cl[] = {6};
    long long ll[] = {7, 8};
    const long long cll[] = {9};
    double d[] = {1.5, 2.5};
    const double cd[] = {3.5};
    float f[] = {4.5f, 5.5f};
    const float cf[] = {6.5f};
    char first[] = "a";
    char second[] = "b";
    char *s[] = {first, second};
    char *const cs[] = {second};
    // What an array of literals is, and the same with the array itself const.
    const char *k[] = {"c", "d"};
    const char *const ck[] = {"e"};

    morfo_print(i, 2);
    morfo_print(ci, 1);
    morfo_print(l, 2);
    morfo_print(cl, 1);
    morfo_print(ll, 2);
    morfo_print(cll, 1);
    morfo_print(d, 2);
    morfo_print(cd, 1);
    morfo_print(f, 2);
    morfo_print(cf, 1);
    morfo_print(s, 2);
    morfo_print(cs, 1);
    morfo_print(k, 2);
    morfo_print(ck, 1);
    morfo_print_sep(i, 2, ", ");
    morfo_print_sep(ci, 1, ", ");
    morfo_print_sep(l, 2, "-");
    morfo_print_sep(cl, 1, "-");
    morfo_print_sep(ll, 2, "-");
    morfo_print_sep(cll, 1, "-");
    morfo_print_sep(d, 2, "|");
    morfo_print_sep(cd, 1, "|");
    morfo_print_sep(f, 2, "|");
    morfo_print_sep(cf, 1, "|");
    morfo_print_sep(s, 2, "+");
    morfo_print_sep(cs, 1, "+");
    morfo_print_sep(k, 2, "+");
    morfo_print_sep(ck, 1, "+");
    morfo_println(i, 2);
    morfo_println(ci, 1);
    morfo_println(l, 2);
    morfo_println(cl, 1);
    morfo_println(ll, 2);
    morfo_println(cll, 1);
    morfo_println(d, 2);
    morfo_println(cd, 1);
    morfo_println(f, 2);
    morfo_println(cf, 1);
    morfo_println(s, 2);
    morfo_println(cs, 1);
    morfo_println(k, 2);
    morfo_println(ck, 1);
}

static void test_prints() {
    char text[512];
    capture_output(print_arms, text, sizeof text);
    static const char expected[] =
        "1 2\n" "3\n" "4 5\n" "6\n" "7 8\n" "9\n" "1.5 2.5\n" "3.5\n" "4.5 5.5\n" "6.5\n" "a b\n" "b\n" "c d\n" "e\n"
        "1, 2\n" "3\n" "4-5\n" "6\n" "7-8\n" "9\n" "1.5|2.5\n" "3.5\n" "4.5|5.5\n" "6.5\n" "a+b\n" "b\n" "c+d\n" "e\n"
        "1\n2\n" "3\n" "4\n5\n" "6\n" "7\n8\n" "9\n" "1.5\n2.5\n" "3.5\n" "4.5\n5.5\n" "6.5\n" "a\nb\n" "b\n" "c\nd\n" "e\n";
    CHECK(strcmp(text, expected) == 0);
}

int main() {
    redirect_stdin_to_file();
    test_reads();
    test_prints();
    return morfo_test_report();
}
