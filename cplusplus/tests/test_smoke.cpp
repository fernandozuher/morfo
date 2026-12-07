import std;
import morfo;

#include "morfo_test.hpp"

int main()
{
    const std::vector values{1, 2, 3};
    CHECK(morfo::sum(values) == 6);
    return morfo_test::report();
}
