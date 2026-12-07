cmake_minimum_required(VERSION 3.28)

project(morfo-c C)

# The port relies on _Generic and VLAs, so the C23 setting is load-bearing,
# not cosmetic: dropping to an older standard does not merely lose warnings,
# it stops the headers compiling.
set(CMAKE_C_STANDARD 23)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

add_subdirectory(MorfoLibrary)
add_subdirectory(MorfoClient)

# include(CTest) defines BUILD_TESTING, on by default; a project pulling in
# MorfoLibrary by itself never reaches this file and builds no tests.
include(CTest)
if(BUILD_TESTING)
    add_subdirectory(tests)
endif()
