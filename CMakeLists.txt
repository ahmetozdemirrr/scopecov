cmake_minimum_required(VERSION 3.20)
project(scopecov VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

option(SCOPECOV_WERROR "Treat compiler warnings as errors" OFF)
option(SCOPECOV_STATIC_RUNTIME
    "Link the C++ runtime statically, so the binary runs on its own (GCC)" OFF)

add_library(scopecov_options INTERFACE)
target_include_directories(scopecov_options INTERFACE include src)
target_compile_definitions(scopecov_options INTERFACE
    SCOPECOV_VERSION="${PROJECT_VERSION}")
target_compile_options(scopecov_options INTERFACE
    $<IF:$<CXX_COMPILER_ID:MSVC>,/W4,-Wall -Wextra -Wpedantic -Wshadow -Wconversion -Wno-missing-field-initializers>
    $<$<BOOL:${SCOPECOV_WERROR}>:$<IF:$<CXX_COMPILER_ID:MSVC>,/WX,-Werror>>)

# The modules; which may include which is checked by the module_deps test.
add_library(scopecov_core STATIC
    src/core/path.cpp
    src/support/json.cpp
    src/support/yaml.cpp
    src/support/process.cpp
    src/parse/gcov_json.cpp
    src/parse/report_json.cpp
    src/scope/target.cpp
    src/aggregate/merge.cpp
    src/aggregate/runs.cpp
    src/aggregate/summary.cpp
    src/aggregate/diff.cpp
    src/report/terminal.cpp
    src/report/json.cpp
    src/report/html.cpp
    src/report/format.cpp
    src/report/diff.cpp
    src/discover/notes.cpp
    src/discover/ctest.cpp
    src/discover/cases.cpp
    src/collect/gcov.cpp
    src/collect/run.cpp
    src/collect/stream.cpp
    src/collect/target.cpp
    src/cli/config.cpp
    src/cli/plan.cpp)
target_link_libraries(scopecov_core PUBLIC scopecov_options)

add_executable(scopecov src/cli/main.cpp)
target_link_libraries(scopecov PRIVATE scopecov_core)
find_package(Threads REQUIRED)
target_link_libraries(scopecov PRIVATE Threads::Threads)
if(SCOPECOV_STATIC_RUNTIME AND CMAKE_CXX_COMPILER_ID STREQUAL "GNU")
    # MinGW: -static also takes in winpthread; elsewhere glibc stays shared.
    target_link_options(scopecov PRIVATE -static-libgcc -static-libstdc++
        $<$<PLATFORM_ID:Windows>:-static>)
endif()

include(CTest)
if(BUILD_TESTING)
    add_subdirectory(tests)
endif()
