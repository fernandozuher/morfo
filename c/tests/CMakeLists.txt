# One executable per test file, each a CTest test of its own, so a crash in
# one takes only that one down. CONFIGURE_DEPENDS: the generator under
# tests/ adds files here, and a stale glob would silently skip them.
file(GLOB morfo_test_sources CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/test_*.c)

foreach(source IN LISTS morfo_test_sources)
    cmake_path(GET source STEM name)
    add_executable(${name} ${source})
    target_link_libraries(${name} PRIVATE morfo m)
    target_compile_definitions(${name} PRIVATE
        MORFO_SHARED_CASES="${CMAKE_SOURCE_DIR}/../tests/shared/cases"
        _POSIX_C_SOURCE=200809L)
    target_include_directories(${name} PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
    # A _Generic arm naming the wrong function is otherwise only a warning,
    # and on LP64 `long *` and `long long *` differ in type and not in size.
    target_compile_options(${name} PRIVATE -Werror=incompatible-pointer-types)
    add_test(NAME ${name} COMMAND ${name})
endforeach()

# Not a test of its own: tests/run_io.py runs it against the I/O fixtures.
add_executable(io_driver io_driver.c)
target_link_libraries(io_driver PRIVATE morfo)
