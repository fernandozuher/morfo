#ifndef MORFO_PARSE_H
#define MORFO_PARSE_H

/*
 * Checked string-to-number conversions shared by read.c and readln.c. Not
 * in include/: an implementation detail, like tokenizer.h and alloc.h.
 *
 * Every conversion is checked, where a bare strtol/strtod whose result
 * is used as it comes has three silent-garbage paths:
 *
 *   - a malformed token ("abc") converts to 0, indistinguishable from
 *     the caller genuinely reading a 0;
 *   - an out-of-range token sets errno to ERANGE and returns LONG_MAX,
 *     which nothing looks at;
 *   - an int arm casting a 64-bit long down reads "3000000000" as
 *     -1294967296 — a value that then flows into morfo_read_n_alloc as
 *     an element count.
 *
 * A failed conversion ends the process with a message on stderr, the same
 * way an allocation failure does. That is the whole error-reporting
 * vocabulary this port has: C has no exceptions, and returning a code
 * would have to reshape every read signature.
 */

#include <errno.h>
#include <limits.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>

static inline void morfo_parse_fail(const char *token, const char *type) {
    fprintf(stderr, "morfo: cannot parse \"%s\" as %s\n", token, type);
    exit(EXIT_FAILURE);
}

/*
 * Shared prologue: rejects an empty token and a token with no leading
 * digits. `end` is where the conversion stopped; a conversion that
 * consumed nothing leaves it equal to the start.
 */
static inline void morfo_parse_check(const char *token, const char *end, int saved_errno,
                                     const char *type) {
    if (token[0] == '\0' || end == token) {
        morfo_parse_fail(token, type);
    }

    /* Trailing whitespace is fine; trailing anything else is not. */
    while (*end == ' ' || *end == '\t' || *end == '\n' || *end == '\r') {
        end++;
    }
    if (*end != '\0') {
        morfo_parse_fail(token, type);
    }

    if (saved_errno == ERANGE) {
        fprintf(stderr, "morfo: \"%s\" is out of range for %s\n", token, type);
        exit(EXIT_FAILURE);
    }
}

static inline long long morfo_parse_longlong(const char *token) {
    char *end;
    errno = 0;
    const long long value = strtoll(token, &end, 10);
    morfo_parse_check(token, end, errno, "long long");
    return value;
}

/* `type` is the name the caller asked for, so that a failed morfo_read(int)
 * says "int" rather than the "long" this happens to convert through. */
static inline long morfo_parse_long_as(const char *token, const char *type) {
    char *end;
    errno = 0;
    const long value = strtol(token, &end, 10);
    morfo_parse_check(token, end, errno, type);
    return value;
}

static inline long morfo_parse_long(const char *token) {
    return morfo_parse_long_as(token, "long");
}

/*
 * Narrows explicitly rather than casting: the range check is the point,
 * since a truncated count is what turns a bad token into a bad allocation.
 */
static inline int morfo_parse_int(const char *token) {
    const long value = morfo_parse_long_as(token, "int");
    if (value < INT_MIN || value > INT_MAX) {
        fprintf(stderr, "morfo: \"%s\" is out of range for int\n", token);
        exit(EXIT_FAILURE);
    }
    return (int)value;
}

/* Whether `text` is `word`, letter for letter, in either case. */
static inline bool morfo_parse_is_word(const char *text, const char *word) {
    while (*word != '\0' && (*text | 0x20) == *word) {
        text++;
        word++;
    }
    return *word == '\0' && *text == '\0';
}

/*
 * What a floating-point token may be (docs/modules/io-input.md): an optional
 * sign, then decimal digits with an optional fraction and exponent, or inf,
 * infinity or nan in any case.
 *
 *     [+-]? ( digits [ . [digits] ] | . digits ) ( [eE] [+-]? digits )?
 *
 * strtod takes more than that: a hexadecimal "0x10" or "0x1p3", and
 * "nan(chars)". Those are refused here, before it sees them.
 */
static inline bool morfo_parse_is_floating(const char *token) {
    if (*token == '+' || *token == '-') {
        token++;
    }
    if (morfo_parse_is_word(token, "inf") || morfo_parse_is_word(token, "infinity") ||
        morfo_parse_is_word(token, "nan")) {
        return true;
    }
    const char *digits = token;
    while (*token >= '0' && *token <= '9') {
        token++;
    }
    size_t count = (size_t)(token - digits);
    if (*token == '.') {
        digits = ++token;
        while (*token >= '0' && *token <= '9') {
            token++;
        }
        count += (size_t)(token - digits);
    }
    if (count == 0) {
        return false;
    }
    if (*token == 'e' || *token == 'E') {
        token++;
        if (*token == '+' || *token == '-') {
            token++;
        }
        if (*token < '0' || *token > '9') {
            return false;
        }
        while (*token >= '0' && *token <= '9') {
            token++;
        }
    }
    return *token == '\0';
}

/*
 * Shared epilogue of the two floating-point arms. ERANGE alone is not the
 * test: strtod sets it for every subnormal result as well, which left
 * morfo_read(double) unable to read the 5e-324 that morfo_print writes. A
 * token is out of range when it names a number and the answer is an
 * infinity; one under the smallest value rounds to a subnormal or to zero,
 * as any other decimal rounds to the nearest value there is.
 *
 * The end is checked as well: under a locale whose decimal point is not
 * '.', strtod stops at it.
 */
static inline void morfo_parse_check_floating(const char *token, const char *end, bool infinite,
                                              const char *type) {
    if (*end != '\0') {
        morfo_parse_fail(token, type);
    }
    const char *first = token + (*token == '+' || *token == '-');
    if (infinite && (*first | 0x20) != 'i') {
        fprintf(stderr, "morfo: \"%s\" is out of range for %s\n", token, type);
        exit(EXIT_FAILURE);
    }
}

static inline double morfo_parse_double(const char *token) {
    if (!morfo_parse_is_floating(token)) {
        morfo_parse_fail(token, "double");
    }
    char *end;
    const double value = strtod(token, &end);
    morfo_parse_check_floating(token, end, isinf(value), "double");
    return value;
}

static inline float morfo_parse_float(const char *token) {
    if (!morfo_parse_is_floating(token)) {
        morfo_parse_fail(token, "float");
    }
    char *end;
    const float value = strtof(token, &end);
    morfo_parse_check_floating(token, end, isinf(value), "float");
    return value;
}

#endif
