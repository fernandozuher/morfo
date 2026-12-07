#ifndef MORFO_TOKENIZER_H
#define MORFO_TOKENIZER_H

/*
 * Shared stdin tokenizer used by every read function in this library.
 * Mirrors C++'s operator>> stream semantics: whitespace (spaces, tabs,
 * newlines) is just a delimiter, not a line boundary.
 *
 * It reads through stdin itself and keeps no buffer of its own, so a scanf
 * or a getchar of the caller's carries on from the byte after the one that
 * ended the last token or line.
 */

#include <stddef.h>
#include <stdlib.h>

/* The longest token that needs no allocation: any number a caller writes. */
static constexpr size_t MORFO_TOKEN_INLINE = 64;

/*
 * A token read for parsing. `text` is null-terminated and points at `small`
 * when the token fits there, at an allocation when it does not.
 */
typedef struct {
    char *text;
    size_t len;
    char small[MORFO_TOKEN_INLINE];
} morfo_token;

/*
 * Reads the next whitespace-delimited token from stdin into `token`,
 * skipping leading whitespace (including newlines) first. Give it to
 * morfo_token_free once it has been parsed.
 */
void morfo_token_read(morfo_token *token);

static inline void morfo_token_free(morfo_token *token) {
    if (token->text != token->small) {
        free(token->text);
    }
}

/*
 * The same token in a heap-allocated, null-terminated buffer of its own.
 * Caller owns the returned buffer and must free() it.
 */
char *morfo_next_token(void);

/* Reads the next token and keeps none of it. */
void morfo_skip_token(void);

/*
 * Reads the next non-blank line from stdin into a heap-allocated,
 * null-terminated buffer (without the trailing newline), skipping leading
 * whitespace (including newlines) first — mirrors C++'s
 * `std::getline(is >> std::ws, line)`. Caller owns the returned buffer and
 * must free() it.
 */
char *morfo_next_line(void);

#endif
