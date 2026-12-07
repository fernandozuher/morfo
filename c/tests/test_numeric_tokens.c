/*
 * What a numeric token may be (docs/modules/io-input.md): for an integer an
 * optional sign and decimal digits; for a floating-point type decimal digits
 * with an optional fraction and exponent, or inf, infinity or nan in any
 * case. Whatever strtod takes besides is refused ("0x10", "nan(abc)"). A
 * number past the largest value is out of range, as an integer is; one under
 * the smallest rounds to a subnormal or to zero, though strtod reports ERANGE
 * for it: morfo_read(double) reads the 5e-324 that morfo_print writes.
 */
#include <float.h>
#include <limits.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>
#include <unistd.h>

#include "morfo_test.h"

#include "morfo/print.h"
#include "morfo/read.h"

/* One token on the child's stdin; the value comes back through a pipe, and a
 * token that ends the process leaves the pipe empty. */
#define DEFINE_READ_TOKEN(suffix, T) \
    static bool read_##suffix(const char *token, T *value) { \
        int ends[2]; \
        if (pipe(ends) != 0) { \
            return false; \
        } \
        fflush(stdout); \
        fflush(stderr); \
        const pid_t child = fork(); \
        if (child == 0) { \
            close(ends[0]); \
            FILE *input = tmpfile(); \
            fputs(token, input); \
            fputc('\n', input); \
            fflush(input); \
            rewind(input); \
            dup2(fileno(input), STDIN_FILENO); \
            fclose(stderr); \
            const T got = morfo_read(T); \
            const ssize_t sent = write(ends[1], &got, sizeof got); \
            _exit(sent == (ssize_t) sizeof got ? 0 : 2); \
        } \
        close(ends[1]); \
        const ssize_t got = read(ends[0], value, sizeof *value); \
        close(ends[0]); \
        int status = 0; \
        waitpid(child, &status, 0); \
        return got == (ssize_t) sizeof *value && WIFEXITED(status) && WEXITSTATUS(status) == 0; \
    }

DEFINE_READ_TOKEN(int, int)
DEFINE_READ_TOKEN(long_long, long long)
DEFINE_READ_TOKEN(double, double)
DEFINE_READ_TOKEN(float, float)

static void test_an_integer_is_a_sign_and_decimal_digits() {
    static const struct {
        const char *token;
        int value;
    } read[] = {{"10", 10}, {"+5", 5}, {"-5", -5}, {"-0", 0}, {"010", 10}, {"08", 8},
                {"2147483647", INT_MAX}, {"-2147483648", INT_MIN}};
    for (size_t i = 0; i < sizeof read / sizeof read[0]; i++) {
        int value = 0;
        CHECK(read_int(read[i].token, &value));
        CHECK(value == read[i].value);
    }
    static const char *const refused[] = {"0x10", "0b11", "0o17", "1_000", "1e3", "12abc", "5.0", "--5", "+-5",
                                          "+", "-", "1,5", "2147483648", "-2147483649", "\xd9\xa3"};
    for (size_t i = 0; i < sizeof refused / sizeof refused[0]; i++) {
        int value = 0;
        CHECK(!read_int(refused[i], &value));
    }
    long long wide = 0;
    CHECK(read_long_long("9223372036854775807", &wide) && wide == LLONG_MAX);
    CHECK(read_long_long("-9223372036854775808", &wide) && wide == LLONG_MIN);
    CHECK(!read_long_long("9223372036854775808", &wide));
    CHECK(!read_long_long("0x10", &wide));
}

static void test_a_floating_point_token_is_decimal() {
    static const struct {
        const char *token;
        double value;
    } read[] = {{"1.5", 1.5}, {"+1.5", 1.5}, {"-1.5", -1.5}, {".5", 0.5}, {"5.", 5.0}, {"5", 5.0},
                {"1e3", 1000.0}, {"1E+3", 1000.0}, {"+.5e-1", 0.05}, {"010.50", 10.5}, {"1e-2", 0.01}};
    for (size_t i = 0; i < sizeof read / sizeof read[0]; i++) {
        double value = 0;
        CHECK(read_double(read[i].token, &value));
        CHECK(value == read[i].value);
        float narrow = 0;
        CHECK(read_float(read[i].token, &narrow));
        CHECK(narrow == (float) read[i].value);
    }
    static const char *const refused[] = {"0x10", "0x1p3", "1p3", "1e", "1e+", "e5", ".", "+", "-", "+.", "1_000.5",
                                          "1,5", "1.5f", "1d", "1.5abc", "1.5.2", "--1", "\xd9\xa1.\xd9\xa5"};
    for (size_t i = 0; i < sizeof refused / sizeof refused[0]; i++) {
        double value = 0;
        float narrow = 0;
        CHECK(!read_double(refused[i], &value));
        CHECK(!read_float(refused[i], &narrow));
    }
}

static void test_inf_infinity_and_nan_in_any_case() {
    static const char *const infinite[] = {"inf", "Infinity", "+Inf", "INF", "infinity", "+INFINITY"};
    for (size_t i = 0; i < sizeof infinite / sizeof infinite[0]; i++) {
        double value = 0;
        float narrow = 0;
        CHECK(read_double(infinite[i], &value) && value == INFINITY);
        CHECK(read_float(infinite[i], &narrow) && narrow == INFINITY);
    }
    double value = 0;
    CHECK(read_double("-inf", &value) && value == -INFINITY);
    CHECK(read_double("-Infinity", &value) && value == -INFINITY);
    static const char *const not_a_number[] = {"nan", "NaN", "NAN", "+nan", "-nan"};
    for (size_t i = 0; i < sizeof not_a_number / sizeof not_a_number[0]; i++) {
        float narrow = 0;
        CHECK(read_double(not_a_number[i], &value) && isnan(value));
        CHECK(read_float(not_a_number[i], &narrow) && isnan(narrow));
    }
    /* The words and nothing around them: strtod also takes "nan(chars)". */
    static const char *const refused[] = {"nan(abc)", "nan()", "nanx", "na", "in", "infinit", "infinityx", "i", "n",
                                          "++inf", "inf.", "1inf"};
    for (size_t i = 0; i < sizeof refused / sizeof refused[0]; i++) {
        CHECK(!read_double(refused[i], &value));
    }
}

static void test_past_the_largest_is_refused_and_under_the_smallest_rounds() {
    double value = 0;
    CHECK(!read_double("1e400", &value));
    CHECK(!read_double("-1e400", &value));
    CHECK(!read_double("1.8e308", &value));
    CHECK(read_double("1e-400", &value) && value == 0.0 && !signbit(value));
    CHECK(read_double("-1e-400", &value) && value == 0.0 && signbit(value));
    CHECK(read_double("5e-324", &value) && value == DBL_TRUE_MIN);
    CHECK(read_double("2e-310", &value) && value == 2e-310);
    CHECK(read_double("1.7976931348623157e308", &value) && value == DBL_MAX);
    float narrow = 0;
    CHECK(!read_float("1e39", &narrow));
    CHECK(!read_float("-3.5e38", &narrow));
    CHECK(read_float("1e-46", &narrow) && narrow == 0.0f);
    CHECK(read_float("1e-45", &narrow) && narrow == FLT_TRUE_MIN);
    CHECK(read_float("3.4028235e38", &narrow) && narrow == FLT_MAX);
}

/* What morfo_println writes, morfo_read reads: the smallest subnormal comes
 * out as 0.000...5, a token strtod reports as out of range. */
static double printed[] = {DBL_TRUE_MIN, -DBL_TRUE_MIN, DBL_MIN / 2, DBL_MAX, 0.1, -0.0, INFINITY, -INFINITY};
enum { PRINTED = sizeof printed / sizeof printed[0] };

static void test_what_println_writes_is_read_back() {
    FILE *written = tmpfile();
    fflush(stdout);
    const int saved = dup(STDOUT_FILENO);
    dup2(fileno(written), STDOUT_FILENO);
    morfo_println(printed, PRINTED);
    fflush(stdout);
    dup2(saved, STDOUT_FILENO);
    close(saved);
    rewind(written);
    char line[512];
    for (size_t i = 0; i < PRINTED; i++) {
        CHECK(fgets(line, sizeof line, written) != nullptr);
        line[strcspn(line, "\n")] = '\0';
        double value = 0;
        CHECK(read_double(line, &value));
        CHECK(memcmp(&value, &printed[i], sizeof value) == 0);
    }
    fclose(written);
}

int main() {
    test_an_integer_is_a_sign_and_decimal_digits();
    test_a_floating_point_token_is_decimal();
    test_inf_infinity_and_nan_in_any_case();
    test_past_the_largest_is_refused_and_under_the_smallest_rounds();
    test_what_println_writes_is_read_back();
    return morfo_test_report();
}
