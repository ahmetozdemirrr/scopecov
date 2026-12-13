cmake_minimum_required(VERSION 3.20)

# The version lives only in include/scopecov/version.hpp.
file(STRINGS include/scopecov/version.hpp version_line REGEX "version = \"")
string(REGEX MATCH "[0-9]+\\.[0-9]+\\.[0-9]+" scopecov_version "${version_line}")

project(scopecov VERSION ${scopecov_version} LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

option(SCOPECOV_WERROR "Treat compiler warnings as errors" OFF)

add_executable(scopecov src/cli/main.cpp)
target_include_directories(scopecov PRIVATE include)
target_compile_options(scopecov PRIVATE
    -Wall -Wextra -Wpedantic -Wshadow -Wconversion
    $<$<BOOL:${SCOPECOV_WERROR}>:-Werror>)

# CLI smoke tests. Unit and integration suites will be added once the test
# framework decision (docs/decisions/0004-test-framework.md) is made.
enable_testing()

add_test(NAME cli.version COMMAND scopecov --version)
set_tests_properties(cli.version PROPERTIES
    PASS_REGULAR_EXPRESSION "^scopecov ${PROJECT_VERSION}\n$")

add_test(NAME cli.help COMMAND scopecov --help)
set_tests_properties(cli.help PROPERTIES PASS_REGULAR_EXPRESSION "Usage: scopecov")

add_test(NAME cli.unknown-option COMMAND scopecov --no-such-option)
set_tests_properties(cli.unknown-option PROPERTIES WILL_FAIL TRUE)
