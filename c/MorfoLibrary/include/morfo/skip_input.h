#ifndef MORFO_SKIP_INPUT_H
#define MORFO_SKIP_INPUT_H

#include <stddef.h>

/*
 * Reads and discards a single whitespace-delimited token, for input that
 * must be consumed from stdin but isn't otherwise needed. No type
 * dispatch is needed here (unlike morfo_read(T)) since the token is
 * thrown away regardless of what type it would have parsed as.
 */
void morfo_skip_input(void);

/*
 * Reads and discards exactly `n` whitespace-delimited tokens (may span
 * lines).
 */
void morfo_skip_input_n(size_t n);

#endif
