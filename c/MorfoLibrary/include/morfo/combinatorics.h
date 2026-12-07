#ifndef MORFO_COMBINATORICS_H
#define MORFO_COMBINATORICS_H

/*
 * Umbrella header for the combinatorics module, the same
 * one-#include-instead-of-many role morfo/io.h, morfo/math.h and
 * morfo/collections.h play.
 *
 * Holds the in-place pair, next_permutation and prev_permutation. The
 * two generators of the module, combinations and permutations, are
 * deferred in this port rather than omitted: yielding C(n, r) selections
 * means a jagged allocation the caller has to free or a visitor
 * callback, and neither is a shape anything else in the C port takes.
 * The operation belongs here and the deferral can be reopened.
 * See docs/modules/combinatorics.md.
 */
#include "morfo/next_permutation.h"
#include "morfo/prev_permutation.h"

#endif
