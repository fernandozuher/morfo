#include "morfo/count_substring.h"

#include <assert.h>
#include <string.h>

size_t morfo_count_substring(const char *s, const char *sub) {
    assert(s != nullptr);
    assert(sub != nullptr);

    const size_t length = strlen(sub);
    if (length == 0) {
        return 0;
    }

    size_t occurrences = 0;
    /* Advancing by `length` rather than by 1 is what makes the count
     * non-overlapping, and strstr never returns a pointer past the NUL,
     * so the cursor stays inside the string. */
    for (const char *at = strstr(s, sub); at != nullptr; at = strstr(at + length, sub)) {
        occurrences++;
    }
    return occurrences;
}
