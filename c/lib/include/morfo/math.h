#ifndef MORFO_MATH_H
#define MORFO_MATH_H

/*
 * Umbrella header for the math module — folds over already-materialized
 * arrays of numbers, and the scalar operations that sit on the same
 * ground. Distinct from <math.h> by path and by content: that one is
 * scalar (sqrt, sin, and the two-argument fmax/fmin these two fold).
 * See docs/modules/math.md.
 */
#include "morfo/gcd.h"
#include "morfo/lcm.h"
#include "morfo/max.h"
#include "morfo/max_by.h"
#include "morfo/min.h"
#include "morfo/min_by.h"
#include "morfo/minmax.h"
#include "morfo/mod_pow.h"
#include "morfo/random_int.h"
#include "morfo/saturating_add.h"
#include "morfo/saturating_sub.h"
#include "morfo/sign.h"
#include "morfo/sum.h"

#endif
