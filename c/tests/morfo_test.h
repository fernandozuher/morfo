#ifndef MORFO_TEST_H
#define MORFO_TEST_H

/*
 * The assertions of the C test suite, and nothing else: a check that fails
 * reports its file and line and the run carries on, so one run shows every
 * failure. A test program ends with `return morfo_test_report();`, whose
 * value is the process's exit status, which is what CTest reads.
 */

#include <math.h>
#include <stdio.h>
#include <string.h>

static int morfo_test_checks_run = 0;
static int morfo_test_checks_failed = 0;

static inline void morfo_test_record(bool passed, const char *file, int line, const char *text) {
    morfo_test_checks_run++;
    if (!passed) {
        morfo_test_checks_failed++;
        fprintf(stderr, "%s:%d: failed: %s\n", file, line, text);
    }
}

static inline int morfo_test_report() {
    if (morfo_test_checks_failed > 0) {
        fprintf(stderr, "%d of %d checks failed\n", morfo_test_checks_failed, morfo_test_checks_run);
        return 1;
    }
    printf("%d checks passed\n", morfo_test_checks_run);
    return 0;
}

#define CHECK(condition) morfo_test_record((condition), __FILE__, __LINE__, #condition)

#define CHECK_EQ_ARRAY(actual, expected, count) \
    morfo_test_record((count) == 0 || memcmp((actual), (expected), (count) * sizeof *(actual)) == 0, \
                      __FILE__, __LINE__, #actual " == " #expected)

#endif
