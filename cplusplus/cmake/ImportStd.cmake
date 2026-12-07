# Everything needed to make `import std;` work, factored out so that the
# throwaway projects tests/run_tests.py generates can reuse it instead of
# duplicating the UUID and the workaround below.
#
# include() this BEFORE project() — both settings have to be in place while
# CMake discovers the CXX toolchain, which is what project() triggers.

# `import std;` is still behind an experimental gate in CMake (as of 4.4).
# The UUID is version-specific. If a CMake upgrade breaks this, take the new
# value from Help/dev/experimental.rst in that version's source tree rather
# than guessing.
set(CMAKE_EXPERIMENTAL_CXX_IMPORT_STD "f35a9ac6-8463-4d38-8eec-5d6008153e7d")

# Work around a packaging bug in Ubuntu's libc++-22-dev.
#
# libc++.modules.json points at the std module sources with paths relative to
# its own directory ("../share/libc++/v1/std.cppm"). Those are correct for the
# upstream /usr/lib/llvm-<N>/lib layout, but the package installs the real file
# under the multiarch dir, where ../share does not exist — so CMake resolves
# /lib/share/libc++/v1/std.cppm and fails to generate. /usr/lib/llvm-<N>/lib
# holds a symlink to the same json whose relative paths *do* resolve, so point
# CMake at that copy instead.
#
# Presetting CMAKE_CXX_STDLIB_MODULES_JSON makes CMake skip its own discovery
# (see Compiler/Clang-CXX-CXXImportStd.cmake). Guarded by an existence check,
# so this quietly stops applying once the package is fixed.
if(NOT CMAKE_CXX_STDLIB_MODULES_JSON AND CMAKE_CXX_COMPILER MATCHES "clang")
    execute_process(
        COMMAND "${CMAKE_CXX_COMPILER}" -stdlib=libc++ -print-file-name=libc++.modules.json
        OUTPUT_VARIABLE _reported_json OUTPUT_STRIP_TRAILING_WHITESPACE ERROR_QUIET)
    cmake_path(GET _reported_json PARENT_PATH _reported_dir)

    if(_reported_json AND NOT EXISTS "${_reported_dir}/../share/libc++/v1/std.cppm")
        execute_process(
            COMMAND "${CMAKE_CXX_COMPILER}" -print-resource-dir
            OUTPUT_VARIABLE _resource_dir OUTPUT_STRIP_TRAILING_WHITESPACE ERROR_QUIET)
        cmake_path(SET _llvm_lib NORMALIZE "${_resource_dir}/../..")

        if(EXISTS "${_llvm_lib}/../share/libc++/v1/std.cppm")
            set(CMAKE_CXX_STDLIB_MODULES_JSON "${_llvm_lib}/libc++.modules.json")
            message(STATUS "Using std module metadata from ${CMAKE_CXX_STDLIB_MODULES_JSON} (multiarch copy has unresolvable relative paths)")
        endif()
    endif()
endif()
