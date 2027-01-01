cmake_minimum_required(VERSION 3.16)
project(hello VERSION 1.0)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# The thing we want to build, and what it is made from
add_executable(hello main.cpp)

# Fill in the @...@ blanks. This happens in the configure step
string(TIMESTAMP BUILD_TIME "%Y-%m-%d %H:%M:%S")
configure_file(configure/about.txt resources/about.txt @ONLY)

# After linking, put the data files next to the program
add_custom_command(TARGET hello POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        ${CMAKE_SOURCE_DIR}/resources $<TARGET_FILE_DIR:hello>/resources)

# Tests: run the program and look at what it prints
enable_testing()
add_test(NAME greeting COMMAND hello)
set_tests_properties(greeting PROPERTIES PASS_REGULAR_EXPRESSION "Hello from a resource file")
add_test(NAME version COMMAND hello -v)
set_tests_properties(version PROPERTIES PASS_REGULAR_EXPRESSION "Version ${PROJECT_VERSION_MAJOR}\\.${PROJECT_VERSION_MINOR}")
