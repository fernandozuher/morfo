#ifndef MORFO_ARMS_H
#define MORFO_ARMS_H

/*
 * What the per-arm tests share. Each `arms_*.inc` is instantiated once per
 * type arm, with T, SUFFIX and (for `char`) IS_CHAR defined by the includer;
 * NAME(x) keeps the per-arm helpers apart.
 *
 * TYPE_IS proves the _Generic arm chose the right return type, the one thing
 * value checks cannot see on an LP64 target, where `long` and `long long`
 * have the same width. The operand of _Generic is never evaluated, so these
 * are constant expressions.
 */
#define TYPE_IS(expr, Type) _Generic((expr), Type: 1, default: 0)

#define MORFO_ARMS_CAT_(a, b) a##_##b
#define MORFO_ARMS_CAT(a, b) MORFO_ARMS_CAT_(a, b)
#define NAME(x) MORFO_ARMS_CAT(x, SUFFIX)

#endif
