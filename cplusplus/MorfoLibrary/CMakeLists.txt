add_library(morfo)

# Every .ixx here is a module interface unit, so all of them belong in the
# CXX_MODULES file set — including the partitions, which are interface units
# too. CMake scans the set for imports and derives the build order itself, so
# the order below is presentation only.
target_sources(morfo
    PUBLIC
        FILE_SET CXX_MODULES
        BASE_DIRS ${CMAKE_CURRENT_SOURCE_DIR}
        FILES
            morfo.ixx
            collections/morfo.collections.ixx
            collections/morfo.collections-at.ixx
            collections/morfo.collections-counter.ixx
            collections/morfo.collections-distinct.ixx
            collections/morfo.collections-group_by.ixx
            collections/morfo.collections-reduce_many.ixx
            collections/morfo.collections-unique.ixx
            collections/morfo.collections-zip_longest.ixx
            combinatorics/morfo.combinatorics.ixx
            combinatorics/morfo.combinatorics-common.ixx
            combinatorics/morfo.combinatorics-combinations.ixx
            combinatorics/morfo.combinatorics-permutations.ixx
            math/morfo.math.ixx
            math/morfo.math-common.ixx
            math/morfo.math-gcd.ixx
            math/morfo.math-lcm.ixx
            math/morfo.math-mod_pow.ixx
            math/morfo.math-sign.ixx
            math/morfo.math-sum.ixx
            sets/morfo.sets.ixx
            sets/morfo.sets-common.ixx
            sets/morfo.sets-is_disjoint.ixx
            sets/morfo.sets-is_subset.ixx
            sets/morfo.sets-is_superset.ixx
            strings/morfo.strings.ixx
            strings/morfo.strings-count_substring.ixx
            strings/morfo.strings-repeat.ixx
            strings/morfo.strings-replace.ixx
            strings/morfo.strings-reverse.ixx
            strings/morfo.strings-split_n.ixx
            strings/morfo.strings-trim.ixx
            io/morfo.io.ixx
            io/input/morfo.io.input.ixx
            io/input/file/morfo.io.input.file.ixx
            io/input/file/morfo.io.input.file-common.ixx
            io/input/file/morfo.io.input.file-read.ixx
            io/input/file/morfo.io.input.file-readln.ixx
            io/input/file/morfo.io.input.file-skip_input.ixx
            io/input/file/morfo.io.input.file-skip_input_ln.ixx
            io/output/morfo.io.output.ixx
            io/output/file/morfo.io.output.file.ixx
            io/output/file/morfo.io.output.file-common.ixx
            io/output/file/morfo.io.output.file-print.ixx
            io/output/file/morfo.io.output.file-println.ixx
            morfo.nullish.ixx
            morfo.nullish-common.ixx
            morfo.nullish-or_if_nullptr.ixx
            morfo.nullish-or_if_falsy.ixx
)

target_compile_features(morfo PUBLIC cxx_std_26)
