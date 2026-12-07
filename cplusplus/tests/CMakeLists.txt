# One executable per test file, each a CTest test of its own, so a crash in
# one takes only that one down. CONFIGURE_DEPENDS: the generator under
# tests/ adds files here, and a stale glob would silently skip them.
file(GLOB morfo_test_sources CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/test_*.cpp)

foreach(source IN LISTS morfo_test_sources)
    cmake_path(GET source STEM name)
    add_executable(${name} ${source})
    target_link_libraries(${name} PRIVATE morfo)
    target_compile_definitions(${name} PRIVATE
        MORFO_SHARED_CASES="${CMAKE_SOURCE_DIR}/../tests/shared/cases")
    target_include_directories(${name} PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
    add_test(NAME ${name} COMMAND ${name})
endforeach()

# Not a test of its own: tests/run_io.py runs it against the I/O fixtures.
add_executable(io_driver io_driver.cpp)
target_link_libraries(io_driver PRIVATE morfo)
