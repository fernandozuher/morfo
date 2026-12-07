/*
 * A getchar takes stdin's lock for every byte. POSIX lets a caller hold that
 * lock over a whole token and read under it with getc_unlocked; elsewhere
 * getchar is all ISO C has, and the tokenizer is as before.
 */
#if defined(__unix__) || defined(__APPLE__)
#ifndef _POSIX_C_SOURCE
#define _POSIX_C_SOURCE 200809L
#endif
#define MORFO_LOCK_INPUT() flockfile(stdin)
#define MORFO_UNLOCK_INPUT() funlockfile(stdin)
#define MORFO_NEXT_BYTE() getc_unlocked(stdin)
#else
#define MORFO_LOCK_INPUT() ((void)0)
#define MORFO_UNLOCK_INPUT() ((void)0)
#define MORFO_NEXT_BYTE() getchar()
#endif

#include "tokenizer.h"

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static constexpr size_t MORFO_INITIAL_CAPACITY = 16;

static void out_of_memory(void) {
    fprintf(stderr, "morfo: out of memory\n");
    exit(EXIT_FAILURE);
}

/*
 * Doubles a buffer that holds `len` bytes, under the lock. `fixed` is the
 * buffer that is not the heap's to resize: the first growth out of it is a
 * copy.
 */
static char *grow(char *buf, size_t len, size_t *capacity, const char *fixed) {
    *capacity *= 2;
    char *next;
    if (buf == fixed) {
        next = malloc(*capacity);
        if (next) {
            memcpy(next, buf, len);
        }
    } else {
        next = realloc(buf, *capacity);
        if (!next) {
            free(buf);
        }
    }
    if (!next) {
        MORFO_UNLOCK_INPUT();
        out_of_memory();
    }
    return next;
}

static char *alloc_buffer(size_t capacity) {
    char *buf = malloc(capacity);
    if (!buf) {
        out_of_memory();
    }
    return buf;
}

/*
 * The first byte past the leading whitespace, under the lock. At the end of
 * input the process ends: `what` is what was being read.
 */
static int first_byte(const char *what) {
    int c;
    do {
        c = MORFO_NEXT_BYTE();
    } while (c != EOF && isspace(c));

    if (c == EOF) {
        MORFO_UNLOCK_INPUT();
        fprintf(stderr, "morfo: end of input while reading %s\n", what);
        exit(EXIT_FAILURE);
    }
    return c;
}

void morfo_token_read(morfo_token *token) {
    MORFO_LOCK_INPUT();
    int c = first_byte("a token");

    size_t capacity = sizeof token->small;
    size_t len = 0;
    char *buf = token->small;

    while (c != EOF && !isspace(c)) {
        if (len + 1 >= capacity) {
            buf = grow(buf, len, &capacity, token->small);
        }
        buf[len++] = (char)c;
        c = MORFO_NEXT_BYTE();
    }
    MORFO_UNLOCK_INPUT();

    buf[len] = '\0';
    token->text = buf;
    token->len = len;
}

char *morfo_next_token(void) {
    morfo_token token;
    morfo_token_read(&token);
    if (token.text != token.small) {
        return token.text;
    }
    char *copy = alloc_buffer(token.len + 1);
    memcpy(copy, token.small, token.len + 1);
    return copy;
}

void morfo_skip_token(void) {
    MORFO_LOCK_INPUT();
    int c = first_byte("a token");
    while (c != EOF && !isspace(c)) {
        c = MORFO_NEXT_BYTE();
    }
    MORFO_UNLOCK_INPUT();
}

char *morfo_next_line(void) {
    size_t capacity = MORFO_INITIAL_CAPACITY;
    size_t len = 0;
    char *buf = alloc_buffer(capacity);

    MORFO_LOCK_INPUT();
    int c = first_byte("a line");

    while (c != EOF && c != '\n') {
        if (len + 1 >= capacity) {
            buf = grow(buf, len, &capacity, nullptr);
        }
        buf[len++] = (char)c;
        c = MORFO_NEXT_BYTE();
    }
    MORFO_UNLOCK_INPUT();

    /* Strip a trailing '\r' left by CRLF line endings. */
    if (len > 0 && buf[len - 1] == '\r') {
        len--;
    }

    buf[len] = '\0';
    return buf;
}
