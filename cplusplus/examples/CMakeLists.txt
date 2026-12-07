# usage_example.cpp is compiled but never called — it is the compile-time
# guard over every documented signature: tests/ checks what the functions
# answer, this that every call the docs show compiles.
add_executable(basic
        basic.cpp
        usage_example.cpp
)

target_link_libraries(basic PRIVATE morfo)
