// lcm stops at the first 0, as the module doc says: nothing after a 0 can move
// the answer, and a single-pass source shows what was left unread.
import std;
import morfo;

#include "test_support.hpp"

using support::once;

int main()
{
    auto stops = once<int>({3, 0, 99, 99});
    CHECK(morfo::lcm(stops) == 0);
    // position() counts elements moved past: the 0 at index 1 ends it.
    CHECK(stops.position() == 1);

    auto starts_with_zero = once<int>({0, 1, 2});
    CHECK(morfo::lcm(starts_with_zero) == 0);
    CHECK(starts_with_zero.position() == 0);

    auto no_zero = once<int>({4, 6});
    CHECK(morfo::lcm(no_zero) == 12);
    CHECK(no_zero.position() == 2);

    std::vector<int> source{2, 0, 7, 7};
    int reads = 0;
    auto counted = source | std::views::transform([&reads](int x) {
        ++reads;
        return x;
    });
    CHECK(morfo::lcm(counted) == 0);
    CHECK(reads == 2);

    std::istringstream stream{"6 0 2 5"};
    auto tokens = std::views::istream<int>(stream);
    CHECK(morfo::lcm(tokens) == 0);
    int next = 0;
    stream >> next;
    // The 0 was the last token extracted, so the 2 is still in the stream.
    CHECK(next == 2);
    return morfo_test::report();
}
