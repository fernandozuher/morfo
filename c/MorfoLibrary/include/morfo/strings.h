#ifndef MORFO_STRINGS_H
#define MORFO_STRINGS_H

/*
 * Umbrella header for the strings module, the same
 * one-#include-instead-of-many role morfo/io.h, morfo/math.h and
 * morfo/collections.h play.
 *
 * Holds count_substring, reverse and split_n. All three take char *
 * rather than the six scalar arms the rest of the port dispatches over:
 * a C string is one type, so there is nothing for _Generic to choose
 * between.
 *
 * with_char_at, which the module has in other ports, is omitted in this
 * one rather than deferred — it is the six hosts with an immutable
 * string that need it, and in C it is `s[i] = c`.
 * See docs/modules/strings.md.
 */
#include "morfo/count_substring.h"
#include "morfo/reverse.h"
#include "morfo/split_n.h"

#endif
