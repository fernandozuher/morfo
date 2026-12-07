#include "morfo/skip_input.h"

#include "tokenizer.h"

void morfo_skip_input(void) {
    morfo_skip_token();
}

void morfo_skip_input_n(size_t n) {
    for (size_t i = 0; i < n; i++) {
        morfo_skip_token();
    }
}
