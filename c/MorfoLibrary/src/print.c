#include "morfo/print.h"

#include <assert.h>
#include <float.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>

/* Writes a double, or a float widened to one, as the shortest decimal text
 * that reads back as the same value, with no exponent. "%g" keeps six
 * significant digits, and 1234567.0 comes out as 1.23457e+06: another number.
 *
 * The digits come from "%e" at the fewest digits that read back. One try at
 * DBL_DIG settles most values: where that many digits are enough, the zeros
 * at their end are the only ones to spare. A subnormal has fewer bits than
 * that, so its search starts at one digit. DBL_DECIMAL_DIG always reads
 * back. "%f" then writes the value again, rounded at the place of the last
 * digit kept, which for a value past 2^53 is the whole of its own integer.
 *
 * "%e" rounds to the nearest text, and at a power of two, where the gap
 * below is half the gap above, a text one digit shorter may lie on the far
 * side. Of the powers of two of both types that happens for one, 2^-96 as a
 * float, written with nine digits where eight would do. */
static void morfo_print_floating(double x, bool narrow) {
    if (!isfinite(x)) {
        printf("%g", x);
        return;
    }
    const int most = narrow ? FLT_DECIMAL_DIG : DBL_DECIMAL_DIG;
    const bool subnormal = fabs(x) < (narrow ? (double) FLT_MIN : DBL_MIN);
    char text[32];
    for (int digits = subnormal ? 1 : narrow ? FLT_DIG : DBL_DIG; digits <= most; digits++) {
        snprintf(text, sizeof text, "%.*e", digits - 1, x);
        const bool reads_back = narrow ? strtof(text, nullptr) == (float) x : strtod(text, nullptr) == x;
        if (!reads_back && digits < most) {
            continue;
        }
        const char *exponent = text;
        while (*exponent != 'e') {
            exponent++;
        }
        int kept = digits;
        for (const char *digit = exponent - 1; kept > 1 && *digit == '0'; digit--) {
            kept--;
        }
        const int decimals = kept - 1 - atoi(exponent + 1);
        printf("%.*f", decimals > 0 ? decimals : 0, x);
        return;
    }
}

void morfo_print_sep_int(const int *v, size_t n, const char *sep) {
    assert(n == 0 || v != nullptr);
    assert(sep != nullptr);
    for (size_t i = 0; i < n; i++) {
        if (i > 0) fputs(sep, stdout);
        printf("%d", v[i]);
    }
    putchar('\n');
}

void morfo_print_sep_long(const long *v, size_t n, const char *sep) {
    assert(n == 0 || v != nullptr);
    assert(sep != nullptr);
    for (size_t i = 0; i < n; i++) {
        if (i > 0) fputs(sep, stdout);
        printf("%ld", v[i]);
    }
    putchar('\n');
}

void morfo_print_sep_longlong(const long long *v, size_t n, const char *sep) {
    assert(n == 0 || v != nullptr);
    assert(sep != nullptr);
    for (size_t i = 0; i < n; i++) {
        if (i > 0) fputs(sep, stdout);
        printf("%lld", v[i]);
    }
    putchar('\n');
}

void morfo_print_sep_double(const double *v, size_t n, const char *sep) {
    assert(n == 0 || v != nullptr);
    assert(sep != nullptr);
    for (size_t i = 0; i < n; i++) {
        if (i > 0) fputs(sep, stdout);
        morfo_print_floating(v[i], false);
    }
    putchar('\n');
}

void morfo_print_sep_float(const float *v, size_t n, const char *sep) {
    assert(n == 0 || v != nullptr);
    assert(sep != nullptr);
    for (size_t i = 0; i < n; i++) {
        if (i > 0) fputs(sep, stdout);
        morfo_print_floating((double) v[i], true);
    }
    putchar('\n');
}

void morfo_print_sep_string(char *const *v, size_t n, const char *sep) {
    morfo_print_sep_const_string((const char *const *) v, n, sep);
}

void morfo_print_sep_const_string(const char *const *v, size_t n, const char *sep) {
    assert(n == 0 || v != nullptr);
    assert(sep != nullptr);
    for (size_t i = 0; i < n; i++) {
        if (i > 0) fputs(sep, stdout);
        fputs(v[i], stdout);
    }
    putchar('\n');
}

void morfo_println_int(const int *v, size_t n) {
    assert(n == 0 || v != nullptr);
    for (size_t i = 0; i < n; i++) printf("%d\n", v[i]);
}

void morfo_println_long(const long *v, size_t n) {
    assert(n == 0 || v != nullptr);
    for (size_t i = 0; i < n; i++) printf("%ld\n", v[i]);
}

void morfo_println_longlong(const long long *v, size_t n) {
    assert(n == 0 || v != nullptr);
    for (size_t i = 0; i < n; i++) printf("%lld\n", v[i]);
}

void morfo_println_double(const double *v, size_t n) {
    assert(n == 0 || v != nullptr);
    for (size_t i = 0; i < n; i++) {
        morfo_print_floating(v[i], false);
        putchar('\n');
    }
}

void morfo_println_float(const float *v, size_t n) {
    assert(n == 0 || v != nullptr);
    for (size_t i = 0; i < n; i++) {
        morfo_print_floating((double) v[i], true);
        putchar('\n');
    }
}

void morfo_println_string(char *const *v, size_t n) {
    morfo_println_const_string((const char *const *) v, n);
}

void morfo_println_const_string(const char *const *v, size_t n) {
    assert(n == 0 || v != nullptr);
    for (size_t i = 0; i < n; i++) puts(v[i]);
}
