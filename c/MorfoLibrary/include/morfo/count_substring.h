#ifndef MORFO_COUNT_SUBSTRING_H
#define MORFO_COUNT_SUBSTRING_H

#include <stddef.h>

/*
 * How many **non-overlapping** occurrences of `sub` appear in `s`,
 * scanning left to right. Both are NUL-terminated strings and neither is
 * written to.
 *
 * morfo_count_substring("aaa", "aa") is 1, not 2: the scan resumes past
 * the match it just took, which is the answer Python's str.count, Go's
 * strings.Count and Rust's matches(...).count() all give.
 *
 * An empty `sub` counts **0**, not strlen(s) + 1. The empty string does
 * occur everywhere, and Go and Python do answer len + 1 there; it is a
 * count nobody has a use for and this deliberately does not give it. A
 * `sub` longer than `s` counts 0. The unit is the byte, C's own string
 * element, never the grapheme.
 *
 * O(n * m) worst case, O(1) space. The loop this replaces is the classic
 * off-by-strlen trap: advancing the cursor by one instead of by
 * strlen(sub) counts overlaps, and advancing it past the end counts a
 * match that is not there.
 *
 * No _Generic dispatch and no per-type arms, unlike the array functions
 * of this port: a string in C is a char * and there is nothing to
 * dispatch on. The name is count_substring rather than count because
 * morfo_count already counts the elements of an array equal to a value,
 * and char arms make a string one of those arrays — the two operations
 * would otherwise be one name told apart by whether the second argument
 * happened to be one character long.
 *
 *   char *line = morfo_read(char *);
 *   size_t twos = morfo_count_substring(line, "ab");
 */
size_t morfo_count_substring(const char *s, const char *sub);

#endif
