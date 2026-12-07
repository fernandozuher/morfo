#ifndef MORFO_COLLECTIONS_H
#define MORFO_COLLECTIONS_H

/*
 * Umbrella header for the collections module, the same
 * one-#include-instead-of-many role morfo/io.h and morfo/math.h play.
 *
 * Holds at, choice, chunk_by, count, count_if, counter, distinct,
 * drop_while, is_sorted (and is_sorted_by), largest, merge, nth_element,
 * partition, reduce_many, rotate, sample, shuffle, smallest, sort,
 * take_while, transform, unique and unique_by. `chunk`, `windows` and
 * `zip_longest` are the three the port still defers, having no container
 * to hand a jagged result or a pair back in; chunk_by escapes that by
 * handing back where each run starts.
 *
 * Positions are morfo/search.h, arrangements morfo/combinatorics.h.
 * See docs/modules/collections.md.
 */
#include "morfo/at.h"
#include "morfo/choice.h"
#include "morfo/chunk_by.h"
#include "morfo/count.h"
#include "morfo/count_if.h"
#include "morfo/counter.h"
#include "morfo/distinct.h"
#include "morfo/drop_while.h"
#include "morfo/is_sorted.h"
#include "morfo/largest.h"
#include "morfo/merge.h"
#include "morfo/nth_element.h"
#include "morfo/partition.h"
#include "morfo/reduce_many.h"
#include "morfo/rotate.h"
#include "morfo/sample.h"
#include "morfo/shuffle.h"
#include "morfo/smallest.h"
#include "morfo/sort.h"
#include "morfo/take_while.h"
#include "morfo/transform.h"
#include "morfo/unique.h"
#include "morfo/unique_by.h"

#endif
