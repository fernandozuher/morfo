// combinations and permutations over a view whose begin() is not const. The
// constraints admit it; the view must not ask more of it than they did.
import std;
import morfo;

#include "test_support.hpp"

namespace {

void views_that_only_iterate_when_not_const()
{
    // A random-access, sized view whose begin() is not const: the constraints admit it.
    const std::vector<int> base{0, 1, 2, 3};
    auto tail = base | std::views::drop_while([](int x) { return x == 0; });
    CHECK(((morfo::combinations(tail, 2) | std::ranges::to<std::vector>())
          == std::vector<std::vector<int>>{{1, 2}, {1, 3}, {2, 3}}));
    CHECK(((morfo::permutations(tail, 1) | std::ranges::to<std::vector>())
          == std::vector<std::vector<int>>{{1}, {2}, {3}}));
    CHECK((morfo::permutations(tail) | std::ranges::to<std::vector>()).size() == 6);
}

} // namespace

int main()
{
    views_that_only_iterate_when_not_const();
    return morfo_test::report();
}
