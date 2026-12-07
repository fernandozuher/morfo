#include "morfo_test.h"

#include "morfo/sum.h"

int main() {
    const int values[] = {1, 2, 3};
    CHECK(morfo_sum(values, 3) == 6);
    return morfo_test_report();
}
