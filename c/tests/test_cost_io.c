/*
 * What a read allocates, counted as test_cost.c counts: malloc, realloc and
 * free renamed while the readers' sources are compiled into this file. A
 * number is parsed from a buffer of the caller's frame, and only a string, a
 * line and a result are the heap's.
 */
#include <assert.h>
#include <ctype.h>
#include <errno.h>
#include <limits.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include "morfo_test.h"

static size_t allocations;
static size_t releases;

static void *counting_malloc(size_t size) {
    allocations++;
    return malloc(size);
}

static void *counting_realloc(void *p, size_t size) {
    allocations++;
    return realloc(p, size);
}

static void counting_free(void *p) {
    releases++;
    free(p);
}

#define malloc counting_malloc
#define realloc counting_realloc
#define free counting_free

#include "../MorfoLibrary/src/tokenizer.c"
#include "../MorfoLibrary/src/read.c"
#include "../MorfoLibrary/src/readln.c"
#include "../MorfoLibrary/src/skip_input.c"
#include "../MorfoLibrary/src/skip_input_ln.c"

#undef malloc
#undef realloc
#undef free

enum { TOKENS = 1000 };

/* Standard input becomes `lines` lines of `per_line` copies of `token`. */
static void feed(const char *token, int lines, int per_line) {
    FILE *input = tmpfile();
    CHECK(input != nullptr);
    for (int line = 0; line < lines; line++) {
        for (int i = 0; i < per_line; i++) {
            fprintf(input, "%s%c", token, i + 1 == per_line ? '\n' : ' ');
        }
    }
    rewind(input);
    CHECK(dup2(fileno(input), STDIN_FILENO) == STDIN_FILENO);
    clearerr(stdin);
    allocations = 0;
    releases = 0;
}

static void test_a_number_is_read_with_no_allocation() {
    feed("-123456789", 10, 2 * TOKENS / 10);
    long long sum = 0;
    for (int i = 0; i < TOKENS; i++) {
        sum += morfo_read_longlong();
    }
    CHECK(sum == -123456789LL * TOKENS);
    CHECK(allocations == 0 && releases == 0);

    /* Into an array of the caller's, the same. */
    int numbers[TOKENS / 2];
    morfo_read_n_int(numbers, TOKENS / 2);
    CHECK(numbers[TOKENS / 2 - 1] == -123456789);
    CHECK(allocations == 0 && releases == 0);

    /* The one that makes the array makes only that. */
    double *values = morfo_read_n_alloc_double(TOKENS / 2);
    CHECK(values[0] == -123456789.0);
    CHECK(allocations == 1 && releases == 0);
    free(values);
}

static void test_a_skipped_token_allocates_nothing() {
    feed("a-token-longer-than-the-inline-buffer-so-that-reading-it-would-have-to-allocate", TOKENS, 1);
    morfo_skip_input_n(TOKENS - 1);
    morfo_skip_input();
    CHECK(allocations == 0 && releases == 0);
}

static void test_a_string_is_one_allocation() {
    feed("word", 1, TOKENS);
    for (int i = 0; i < TOKENS; i++) {
        char *word = morfo_read_string();
        CHECK(strcmp(word, "word") == 0);
        free(word);
    }
    CHECK(allocations == TOKENS && releases == 0);
}

static void test_a_line_is_the_line_and_the_result() {
    feed("42", 1, TOKENS);
    size_t count = 0;
    int *numbers = morfo_readln_int(&count);
    CHECK(count == TOKENS && numbers[TOKENS - 1] == 42);
    free(numbers);
    /* The result once, and the line once and each time it doubled from 16 bytes to its 3000. */
    CHECK(allocations <= 1 + 1 + 8);
    CHECK(releases == 1);
}

int main() {
    test_a_number_is_read_with_no_allocation();
    test_a_skipped_token_allocates_nothing();
    test_a_string_is_one_allocation();
    test_a_line_is_the_line_and_the_result();
    return morfo_test_report();
}
