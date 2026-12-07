// A float sum is the true sum rounded once (docs/modules/math.md). It is held
// in double and rounded to float at the end, so the cases here are the ones a
// second rounding gets wrong: a true sum just beside the midpoint of two
// floats, where the double nearest to it is one step from that midpoint.
// The expected values are worked out by hand from the exact sums.
import std;
import morfo;

#include "morfo_test.hpp"

int main()
{
    // 1 + 2^-23 + 2^-24 is the midpoint of 1 + 2^-23 and 1 + 2^-22.
    // The sum is below it by 2^-52 - 2^-60, so it rounds down.
    CHECK(morfo::sum(std::vector<float>{0x1.000002p0F, 0x1p-24F, -0x1p-52F, 0x1p-60F}) == 0x1.000002p0F);
    // 1 + 2^-24 is the midpoint of 1 and 1 + 2^-23. The sum is above it
    // by 2^-52 - 2^-60, so it rounds up.
    CHECK(morfo::sum(std::vector<float>{1.0F, 0x1p-24F, 0x1p-52F, -0x1p-60F}) == 0x1.000002p0F);
    // The same two, negated.
    CHECK(morfo::sum(std::vector<float>{-0x1.000002p0F, -0x1p-24F, 0x1p-52F, -0x1p-60F}) == -0x1.000002p0F);
    CHECK(morfo::sum(std::vector<float>{-1.0F, -0x1p-24F, -0x1p-52F, 0x1p-60F}) == -0x1.000002p0F);

    // What is left below the double still decides a sum on the midpoint's
    // own double: a hair above rounds up, a hair below rounds down.
    CHECK(morfo::sum(std::vector<float>{1.0F, 0x1p-24F, 0x1p-60F}) == 0x1.000002p0F);
    CHECK(morfo::sum(std::vector<float>{0x1.000002p0F, 0x1p-24F, -0x1p-60F}) == 0x1.000002p0F);
    // And an exact midpoint goes to the even float, as one rounding does.
    CHECK(morfo::sum(std::vector<float>{1.0F, 0x1p-24F}) == 1.0F);
    CHECK(morfo::sum(std::vector<float>{0x1.000002p0F, 0x1p-24F}) == 0x1.000004p0F);
    return morfo_test::report();
}
