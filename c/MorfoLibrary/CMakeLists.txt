add_library(morfo STATIC
        src/binary_search.c
        src/choice.c
        src/chunk_by.c
        src/count.c
        src/count_if.c
        src/count_substring.c
        src/counter.c
        src/distinct.c
        src/drop_while.c
        src/gcd.c
        src/is_sorted.c
        src/largest.c
        src/lcm.c
        src/lower_bound.c
        src/max.c
        src/max_by.c
        src/merge.c
        src/min.c
        src/min_by.c
        src/minmax.c
        src/mismatch.c
        src/mod_pow.c
        src/next_permutation.c
        src/nth_element.c
        src/nullish.c
        src/partition.c
        src/prev_permutation.c
        src/print.c
        src/random_int.c
        src/read.c
        src/readln.c
        src/reverse.c
        src/rotate.c
        src/sample.c
        src/saturating_add.c
        src/saturating_sub.c
        src/search.c
        src/shuffle.c
        src/sign.c
        src/skip_input.c
        src/skip_input_ln.c
        src/smallest.c
        src/sort.c
        src/split_n.c
        src/sum.c
        src/take_while.c
        src/tokenizer.c
        src/transform.c
        src/unique.c
        src/unique_by.c
        src/upper_bound.c
)

# include/ is the public surface (morfo/*.h); src/ holds tokenizer.h and
# alloc.h, which are implementation details and deliberately not reachable by
# consumers.
target_include_directories(morfo
        PUBLIC include
        PRIVATE src
)

# PUBLIC: the headers use nullptr, bool and _Generic over C23 types, so a
# project that takes this folder by add_subdirectory builds the library and
# its own sources that include morfo/*.h as C23, whatever its own standard.
target_compile_features(morfo PUBLIC c_std_23)

# PRIVATE: these police morfo's own sources, and must not be forced on a
# consumer's build. -Wconversion is what catches a size computation silently
# changing width, which is the shape of the allocation bug alloc.h guards.
target_compile_options(morfo PRIVATE
        -Wall
        -Wextra
        -Wpedantic
        -Wconversion
        -Wshadow
)
