#ifndef SHARED_CASES_H
#define SHARED_CASES_H

/*
 * Runs the shared case files of tests/shared/cases against a function given
 * as a callback. The format is described in tests/shared/model.py. Everything
 * a case allocates comes from a small arena released after the case, so the
 * suite stays clean under leak checkers.
 */

#include "morfo_test.h"

#include <limits.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>

#define SHARED_MAX_FIELDS 12

typedef struct {
    char *fields[SHARED_MAX_FIELDS];
    int count;
} shared_row;

typedef char *(*shared_fn)(shared_row *);

typedef struct shared_block {
    struct shared_block *next;
    max_align_t payload[];
} shared_block;

static shared_block *shared_blocks = nullptr;

static inline void *shared_alloc(size_t size) {
    shared_block *block = malloc(sizeof(shared_block) + size + 1);
    if (block == nullptr) {
        fputs("out of memory\n", stderr);
        exit(2);
    }
    block->next = shared_blocks;
    shared_blocks = block;
    return block->payload;
}

static inline void shared_release() {
    while (shared_blocks != nullptr) {
        shared_block *next = shared_blocks->next;
        free(shared_blocks);
        shared_blocks = next;
    }
}

static inline char *shared_field(shared_row *r, int i) {
    return r->fields[3 + i];
}

static inline char *shared_dup(const char *s) {
    char *copy = shared_alloc(strlen(s) + 1);
    strcpy(copy, s);
    return copy;
}

static inline int shared_hex(char c) {
    return c <= '9' ? c - '0' : c - 'A' + 10;
}

static inline char *shared_unescape(const char *s, size_t len) {
    char *out = shared_alloc(len + 1);
    size_t j = 0;
    for (size_t i = 0; i < len; i++) {
        if (s[i] == '%') {
            out[j++] = (char)(shared_hex(s[i + 1]) * 16 + shared_hex(s[i + 2]));
            i += 2;
        } else {
            out[j++] = s[i];
        }
    }
    out[j] = '\0';
    return out;
}

/* `"text"` to text; the closing quote is the last character. */
static inline char *shared_str(const char *field) {
    return shared_unescape(field + 1, strlen(field) - 2);
}

/* Splits the inside of a `[...]` on commas, returning the piece count. */
static inline size_t shared_split(char *field, char ***pieces) {
    size_t len = strlen(field);
    field[len - 1] = '\0';
    field++;
    if (*field == '\0') {
        *pieces = nullptr;
        return 0;
    }
    size_t count = 1;
    for (char *p = field; *p; p++) count += *p == ',';
    char **out = shared_alloc(sizeof(char *) * count);
    size_t i = 0;
    out[i++] = field;
    for (char *p = field; *p; p++) {
        if (*p == ',') {
            *p = '\0';
            out[i++] = p + 1;
        }
    }
    *pieces = out;
    return count;
}

static inline char **shared_strs(const char *field, size_t *n) {
    char **pieces;
    char *copy = shared_dup(field);
    *n = shared_split(copy, &pieces);
    char **out = shared_alloc(sizeof(char *) * (*n + 1));
    for (size_t i = 0; i < *n; i++) out[i] = shared_str(pieces[i]);
    return out;
}

static inline int **shared_nints(const char *field, size_t *n) {
    char **pieces;
    char *copy = shared_dup(field);
    *n = shared_split(copy, &pieces);
    int **out = shared_alloc(sizeof(int *) * (*n + 1));
    for (size_t i = 0; i < *n; i++) {
        if (strcmp(pieces[i], "null") == 0) {
            out[i] = nullptr;
        } else {
            out[i] = shared_alloc(sizeof(int));
            *out[i] = atoi(pieces[i]);
        }
    }
    return out;
}

static inline double shared_parse_double(const char *text) {
    if (strcmp(text, "nan") == 0) return NAN;
    if (strcmp(text, "inf") == 0) return INFINITY;
    if (strcmp(text, "-inf") == 0) return -INFINITY;
    return strtod(text, nullptr);
}

static inline double *args_double_exact(const char *field, size_t *n) {
    char **pieces;
    char *copy = shared_dup(field);
    *n = shared_split(copy, &pieces);
    double *out = shared_alloc(sizeof(double) * (*n + 1));
    for (size_t i = 0; i < *n; i++) out[i] = shared_parse_double(pieces[i]);
    return out;
}

/* --- rendering ------------------------------------------------------------ */

static inline char *fmt_i(long long v) {
    char *out = shared_alloc(32);
    snprintf(out, 32, "%lld", v);
    return out;
}

static inline char *fmt_b(bool v) {
    return v ? "true" : "false";
}

static inline char *fmt_f(double v) {
    char *out = shared_alloc(48);
    snprintf(out, 48, "~%.17g", v);
    return out;
}

static inline char *fmt_s(const char *s) {
    char *out = shared_alloc(strlen(s) * 3 + 3);
    size_t j = 0;
    out[j++] = '"';
    for (const char *p = s; *p; p++) {
        unsigned char c = (unsigned char)*p;
        if (strchr("%\",[]{}:", c) != nullptr || c < 0x20 || c == 0x7F) {
            j += (size_t)snprintf(out + j, 4, "%%%02X", c);
        } else {
            out[j++] = (char)c;
        }
    }
    out[j++] = '"';
    out[j] = '\0';
    return out;
}

static inline char *list2(const char *a, const char *b) {
    char *out = shared_alloc(strlen(a) + strlen(b) + 4);
    sprintf(out, "[%s,%s]", a, b);
    return out;
}

static inline char *strs_text(char **parts, size_t n) {
    size_t cap = 4;
    for (size_t i = 0; i < n; i++) cap += strlen(parts[i]) * 3 + 3;
    char *out = shared_alloc(cap);
    char *w = out;
    *w++ = '[';
    for (size_t i = 0; i < n; i++) {
        if (i) *w++ = ',';
        w += sprintf(w, "%s", fmt_s(parts[i]));
    }
    *w++ = ']';
    *w = '\0';
    return out;
}

/*
 * One arm per element type: the helpers the generated code reaches through
 * @arr, @even and the like. Floats cast to `long long` for the even/key
 * tests, since `%` has no float form and the shared cases hold only integers
 * in these arms.
 */
#define SHARED_ARM(T, S) \
    static inline T *args_##S(const char *field, size_t *n) { \
        char **pieces; \
        char *copy = shared_dup(field); \
        *n = shared_split(copy, &pieces); \
        T *out = shared_alloc(sizeof(T) * (*n + 1)); \
        for (size_t i = 0; i < *n; i++) out[i] = (T)strtoll(pieces[i], nullptr, 10); \
        return out; \
    } \
    static inline char *arr_##S(const T *v, size_t n) { \
        char *out = shared_alloc(n * 24 + 3); \
        char *w = out; \
        *w++ = '['; \
        for (size_t i = 0; i < n; i++) { \
            if (i) *w++ = ','; \
            w += sprintf(w, "%lld", (long long)v[i]); \
        } \
        *w++ = ']'; \
        *w = '\0'; \
        return out; \
    } \
    static inline char *one_##S(T v) { return fmt_i((long long)v); } \
    static inline char *runs_##S(const T *v, size_t n, const size_t *starts, size_t m) { \
        char *out = shared_alloc(n * 26 + m * 4 + 3); \
        char *w = out; \
        *w++ = '['; \
        for (size_t i = 0; i < m; i++) { \
            size_t end = i + 1 < m ? starts[i + 1] : n; \
            if (i) *w++ = ','; \
            w += sprintf(w, "%s", arr_##S(v + starts[i], end - starts[i])); \
        } \
        *w++ = ']'; \
        *w = '\0'; \
        return out; \
    } \
    static bool even_##S(T x) { return (long long)x % 2 == 0; } \
    static T plus1_##S(T x) { return (T)(x + 1); } \
    static T key3_##S(T x) { return (T)llabs((long long)x % 3); } \
    static bool same_##S(T a, T b) { return (long long)a % 2 == (long long)b % 2; } \
    static int cmp_desc_##S(T a, T b) { return (b > a) - (b < a); } \
    static int cmp_abs_##S(T a, T b) { \
        long long x = llabs((long long)a), y = llabs((long long)b); \
        return (x > y) - (x < y); \
    }

SHARED_ARM(int, int)
SHARED_ARM(long, long)
SHARED_ARM(long long, llong)
SHARED_ARM(double, double)
SHARED_ARM(float, float)
SHARED_ARM(char, char)

#define SHARED_COUNTER_TEXT(S, E) \
    static inline char *counter_text_##S(const morfo_counter_entry_##E *e, size_t len) { \
        char *out = shared_alloc(len * 48 + 3); \
        char *w = out; \
        *w++ = '{'; \
        for (size_t i = 0; i < len; i++) { \
            if (i) *w++ = ','; \
            w += sprintf(w, "%lld:%zu", (long long)e[i].value, e[i].count); \
        } \
        *w++ = '}'; \
        *w = '\0'; \
        return out; \
    }

static int add_int(int a, int b) { return a + b; }
static int maxf_int(int a, int b) { return a > b ? a : b; }

/* --- running ---------------------------------------------------------------- */

static inline bool shared_is_float_mark(const char *s) {
    return strchr(s, '~') != nullptr;
}

static inline bool shared_numbers_equal(const char *a, const char *b) {
    double x = shared_parse_double(a), y = shared_parse_double(b);
    if (isnan(x) || isnan(y)) return isnan(x) && isnan(y);
    return x == y && signbit(x) == signbit(y);
}

/* Compares two renderings; a float mark on either side compares token by number. */
static inline bool shared_matches(const char *actual, const char *expected) {
    if (!shared_is_float_mark(actual) && !shared_is_float_mark(expected)) {
        return strcmp(actual, expected) == 0;
    }
    char *a = shared_dup(actual), *b = shared_dup(expected);
    if (*a == '~') a++;
    if (*b == '~') b++;
    char *save_a = nullptr, *save_b = nullptr;
    char *ta = strtok_r(a, "[,]", &save_a);
    char *tb = strtok_r(b, "[,]", &save_b);
    while (ta != nullptr && tb != nullptr) {
        if (!shared_numbers_equal(ta, tb)) return false;
        ta = strtok_r(nullptr, "[,]", &save_a);
        tb = strtok_r(nullptr, "[,]", &save_b);
    }
    return ta == nullptr && tb == nullptr;
}

/* Whether an argument of the case holds a number under zero. */
static inline bool shared_has_negative(const shared_row *row) {
    for (int i = 3; i < row->count - 1; i++) {
        for (const char *p = row->fields[i]; *p != '\0'; p++) {
            if (p[0] == '-' && p[1] >= '0' && p[1] <= '9') return true;
        }
    }
    return false;
}

static inline void shared_run(const char *op, const char *arm, shared_fn fn) {
    /*
     * Plain `char` has no negative values where it is unsigned (Linux on ARM,
     * for one): -49 read into it is 207, and orders after every letter. The
     * cases were written with integers, so there the char arm runs the ones
     * whose arguments it can hold.
     */
    const bool no_negatives = CHAR_MIN == 0 && strcmp(arm, "char") == 0;
    char path[512];
    snprintf(path, sizeof path, "%s/%s.txt", MORFO_SHARED_CASES, op);
    FILE *file = fopen(path, "rb");
    if (file == nullptr) {
        morfo_test_record(false, path, 0, "cannot open case file");
        return;
    }
    fseek(file, 0, SEEK_END);
    size_t size = (size_t)ftell(file);
    fseek(file, 0, SEEK_SET);
    char *text = malloc(size + 1);
    size_t got = fread(text, 1, size, file);
    text[got] = '\0';
    fclose(file);

    char *save = nullptr;
    for (char *line = strtok_r(text, "\n", &save); line != nullptr; line = strtok_r(nullptr, "\n", &save)) {
        if (line[0] == '#') continue;
        shared_row row = {.count = 0};
        char *field = line;
        for (;;) {
            char *tab = strchr(field, '\t');
            row.fields[row.count++] = field;
            if (tab == nullptr) break;
            *tab = '\0';
            field = tab + 1;
        }
        const char *ports = row.fields[1];
        bool wanted = ports[0] == '*' || (strstr(ports, ",c,") != nullptr) || strncmp(ports, "c,", 2) == 0 ||
                      strcmp(ports, "c") == 0 || (strlen(ports) > 2 && strcmp(ports + strlen(ports) - 2, ",c") == 0);
        if (wanted && !(no_negatives && shared_has_negative(&row))) {
            char *actual = fn(&row);
            const char *expected = row.fields[row.count - 1];
            morfo_test_checks_run++;
            if (!shared_matches(actual, expected)) {
                morfo_test_checks_failed++;
                fprintf(stderr, "case %s (%s arm, seed in file header) concern \"%s\": expected %s, got %s\n",
                        row.fields[0], arm, row.fields[2], expected, actual);
            }
        }
        shared_release();
    }
    free(text);
}

#endif
