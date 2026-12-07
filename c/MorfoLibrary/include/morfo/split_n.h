#ifndef MORFO_SPLIT_N_H
#define MORFO_SPLIT_N_H

#include <stddef.h>

/*
 * Splits the NUL-terminated string `s` on `sep` into **at most `n`
 * pieces**, the last one holding the rest of the string unsplit, and
 * returns how many pieces there are. Go's strings.SplitN is the
 * precedent and the argument order: "a,b,c,d" on "," with n == 2 gives
 * "a" and "b,c,d".
 *
 * **In place**, as strtok is: the first `n - 1` separators are found
 * left to right without overlapping, each is overwritten with '\0'
 * bytes, and a pointer to the start of each piece goes into `parts`, the
 * caller's array of room for `n`. The pieces are views into `s` — there
 * is nothing to free, and they last as long as `s` does. Unlike strtok
 * this keeps no state between calls and does not merge separators: an
 * empty piece is kept, so "a,,b" on "," gives "a", "", "b".
 *
 * n == 1 gives the whole string as one piece; fewer separators than
 * n - 1 give as many pieces as there are, never padded, and the slots of
 * `parts` past the count are not touched. An empty `s` is one empty
 * piece.
 *
 * **Preconditions: `sep` is not empty and n >= 1**, asserted in debug
 * builds and undefined otherwise — an empty separator splits nowhere and
 * everywhere, and zero pieces cannot hold a string.
 *
 * O(len(s) · len(sep)) worst case, as strstr is, and no allocation. The
 * unit is the byte, so a separator is matched as the bytes it is.
 *
 *   char line[] = "key=value=more";
 *   char *parts[2];
 *   size_t count = morfo_split_n(line, "=", 2, parts);
 *   // parts[0] is "key", parts[1] is "value=more"
 */
size_t morfo_split_n(char *s, const char *sep, size_t n, char **parts);

#endif
