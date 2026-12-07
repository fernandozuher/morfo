# The measurements that need real time, outside CTest and CI. tests/local/growth.py
# configures this directory into a build tree of its own and runs the result.
cmake_minimum_required(VERSION 3.28)

include(${CMAKE_CURRENT_LIST_DIR}/../../cmake/ImportStd.cmake)

project(morfo-local CXX)

set(CMAKE_CXX_STANDARD 26)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_CXX_MODULE_STD ON)

add_subdirectory(${CMAKE_CURRENT_LIST_DIR}/../../MorfoLibrary morfo)

add_executable(growth growth.cpp)
target_link_libraries(growth PRIVATE morfo)
