#include "morfo/split_n.h"

#include <assert.h>
#include <string.h>

size_t morfo_split_n(char *s, const char *sep, size_t n, char **parts) {
    assert(s != nullptr);
    assert(sep != nullptr);
    assert(sep[0] != '\0' && "morfo_split_n: the separator is empty");
    assert(n >= 1 && "morfo_split_n: n must be at least 1");
    assert(parts != nullptr);

    const size_t length = strlen(sep);
    size_t count = 1;
    parts[0] = s;
    /* The search resumes past the separator just split on, so matches
     * never overlap, and stops once n - 1 cuts have been made — the rest
     * of the string, separators and all, is the last piece. strstr never
     * returns a pointer past the NUL, so `at + length` stays inside the
     * string. */
    char *cursor = s;
    while (count < n) {
        char *at = strstr(cursor, sep);
        if (at == nullptr) {
            break;
        }
        memset(at, '\0', length);
        cursor = at + length;
        parts[count] = cursor;
        count++;
    }
    return count;
}
