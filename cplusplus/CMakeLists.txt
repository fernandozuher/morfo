cmake_minimum_required(VERSION 3.28)

# Sets the `import std;` experimental gate and works around Ubuntu's libc++
# packaging bug. Must come before project() — see the file for why.
# tests/run_tests.py includes this same file in the projects it generates.
include(${CMAKE_CURRENT_LIST_DIR}/cmake/ImportStd.cmake)

project(morfo-cpp CXX)

set(CMAKE_CXX_STANDARD 26)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Builds the `std` module itself, which every .ixx here imports. Needs a
# standard library shipping std module sources — libc++ and libstdc++ both do
# — which builds select via -stdlib=libc++ in CMakePresets.json, where it goes
# in CMAKE_CXX_FLAGS so that it is already in effect while CMake probes the
# toolchain. Clang is required for the compiler's sake, not the library's;
# see README.md.
set(CMAKE_CXX_MODULE_STD ON)

add_subdirectory(MorfoLibrary)
add_subdirectory(MorfoClient)

# include(CTest) defines BUILD_TESTING, on by default; a project pulling in
# MorfoLibrary by itself never reaches this file and builds no tests.
include(CTest)
if(BUILD_TESTING)
    add_subdirectory(tests)
endif()
