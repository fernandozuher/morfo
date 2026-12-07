#include "morfo/nullish.h"

#include <assert.h>

/*
 * Returns the first pointer of the `count` in `values` that is not nullptr,
 * or nullptr if there is no such pointer — which covers both an empty array
 * and one that is all nullptr, since the last element of such an array is
 * itself nullptr.
 */
void *morfo_or_if_nullptr(void **values, size_t count) {
    assert(count == 0 || values != nullptr);

    for (size_t i = 0; i < count; i++) {
        if (values[i] != nullptr) {
            return values[i];
        }
    }
    return nullptr;
}

/*
 * morfo_or_if_falsy is the MORFO_OR_2_.._8_ macros over the morfo_or2_*
 * static inline functions, both in nullish.h — nothing to define here,
 * same split as morfo_max_of in max.h/max.c.
 */
