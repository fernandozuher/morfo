/*
 * Tokens and lines of every length across the buffer's growth points. The
 * terminator lands on the last byte of the allocation at exactly these
 * lengths, so a growth test off by one is a one-byte heap overflow that only
 * this file under ASan can see (`cmake --preset asan`).
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include "morfo_test.h"

#include "morfo/io.h"

enum { LONGEST = 140 };

int main() {
    FILE *input = tmpfile();
    CHECK(input != nullptr);
    char expected[LONGEST + 1];
    for (int length = 1; length <= LONGEST; length++) {
        memset(expected, 'x', (size_t)length);
        expected[length] = '\0';
        fprintf(input, "%s\n", expected);
    }
    rewind(input);
    CHECK(dup2(fileno(input), STDIN_FILENO) == STDIN_FILENO);
    for (int length = 1; length <= LONGEST; length++) {
        char *token = morfo_read(char *);
        CHECK(strlen(token) == (size_t)length);
        CHECK(strspn(token, "x") == (size_t)length);
        free(token);
    }
    return morfo_test_report();
}
