#include "morfo/skip_input_ln.h"

#include <stdlib.h>

#include "tokenizer.h"

void morfo_skip_input_ln(void) {
    free(morfo_next_line());
}
