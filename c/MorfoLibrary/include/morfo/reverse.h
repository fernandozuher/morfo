#ifndef MORFO_REVERSE_H
#define MORFO_REVERSE_H

/*
 * Reverses the NUL-terminated string `s` in place and returns it, so the
 * call can be used where the string is wanted:
 *
 *   char *word = morfo_read(char *);
 *   puts(morfo_reverse(word));
 *
 * In place, which C alone among the ten ports can offer — the string is
 * a buffer the caller already owns, where six of the ten have an
 * immutable string and have to allocate. The terminator is left where it
 * is; only the characters before it move. O(n) time, O(1) space.
 *
 * The unit is the byte. A multi-byte UTF-8 character comes back with its
 * bytes in the wrong order, which is the same caveat every host's own
 * reverse carries about the unit it works in — and the reason the JS and
 * TS ports of this function iterate code points rather than code units.
 *
 * An empty string is returned as it is. That is the whole of what this
 * has over the four-line loop: `for (i = 0, j = strlen(s) - 1; i < j;
 * ...)` computes SIZE_MAX for `j` on an empty string, and the loop then
 * walks off both ends.
 */
char *morfo_reverse(char *s);

#endif
