/*
 * "Every argument converts to the type of the first one", header and
 * nullish.md: judged in that type, at every arity. Converted to int, 0.5 is
 * 0 and falsy, so the first truthy argument is the 7. A nested step in
 * `double` would call 0.5 truthy and hand back its truncation.
 */
#include "morfo_arms.h"
#include "morfo_test.h"

#include "morfo/nullish.h"

int main() {
    const int zero = 0;
    const double half = 0.5, seven = 7.0;
    static_assert(TYPE_IS(morfo_or_if_falsy(zero, half, seven), int));
    CHECK(morfo_or_if_falsy(zero, half, seven) == 7);
    CHECK(morfo_or_if_falsy(zero, half, half, half, half, half, half, seven) == 7);
    CHECK(morfo_or_if_falsy(zero, half) == 0);

    const char *text = nullptr;
    /* Arguments after the first convert too: nullptr needs no cast. */
    CHECK(morfo_or_if_falsy(text, nullptr, "x")[0] == 'x');
    return morfo_test_report();
}
