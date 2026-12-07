#include "morfo/reverse.h"

#include <assert.h>
#include <string.h>

char *morfo_reverse(char *s) {
    assert(s != nullptr);

    const size_t length = strlen(s);
    /* The guard is the point: `length - 1` is size_t arithmetic, so an
     * empty string would put the right-hand index at SIZE_MAX. */
    if (length < 2) {
        return s;
    }

    for (size_t left = 0, right = length - 1; left < right; left++, right--) {
        char tmp = s[left];
        s[left] = s[right];
        s[right] = tmp;
    }
    return s;
}
