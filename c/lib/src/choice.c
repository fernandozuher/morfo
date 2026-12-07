#include "morfo/choice.h"

#include <assert.h>

#include "random.h"

#define MORFO_CHOICE_DEFINE(suffix, T) \
    T morfo_choice_##suffix(const T *v, size_t n) { \
        assert(n > 0 && "morfo_choice: the array is empty"); \
        assert(v != nullptr); \
        return v[morfo_random_below_(n)]; \
    }

MORFO_CHOICE_DEFINE(int, int)
MORFO_CHOICE_DEFINE(long, long)
MORFO_CHOICE_DEFINE(longlong, long long)
MORFO_CHOICE_DEFINE(double, double)
MORFO_CHOICE_DEFINE(float, float)
MORFO_CHOICE_DEFINE(char, char)
