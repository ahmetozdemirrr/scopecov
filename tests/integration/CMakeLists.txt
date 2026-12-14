# End to end with the real gcc and gcov next to the C++ compiler (g++ or c++ ->
# gcc, gcov). Skipped when they are not found.
if(NOT CMAKE_CXX_COMPILER_ID STREQUAL "GNU")
    return()
endif()
get_filename_component(compiler_dir "${CMAKE_CXX_COMPILER}" DIRECTORY)
get_filename_component(compiler_name "${CMAKE_CXX_COMPILER}" NAME)
string(REGEX REPLACE "[gc]\\+\\+" "gcc" gcc_name "${compiler_name}")
string(REGEX REPLACE "[gc]\\+\\+" "gcov" gcov_name "${compiler_name}")
find_program(SCOPECOV_TEST_GCC NAMES "${gcc_name}" HINTS "${compiler_dir}" NO_DEFAULT_PATH)
find_program(SCOPECOV_TEST_GCOV NAMES "${gcov_name}" HINTS "${compiler_dir}" NO_DEFAULT_PATH)
if(NOT SCOPECOV_TEST_GCC OR NOT SCOPECOV_TEST_GCOV)
    message(STATUS "scopecov: no gcc/gcov beside ${CMAKE_CXX_COMPILER}, integration tests skipped")
    return()
endif()

add_test(NAME integration.report
    COMMAND ${CMAKE_COMMAND}
        -DSCOPECOV=$<TARGET_FILE:scopecov>
        -DGCC=${SCOPECOV_TEST_GCC}
        -DGCOV=${SCOPECOV_TEST_GCOV}
        -DFIXTURES=${PROJECT_SOURCE_DIR}/tests/fixtures
        -DWORK=${CMAKE_CURRENT_BINARY_DIR}/report
        -P ${CMAKE_CURRENT_SOURCE_DIR}/report.cmake)

add_test(NAME integration.run
    COMMAND ${CMAKE_COMMAND}
        -DSCOPECOV=$<TARGET_FILE:scopecov>
        -DGCC=${SCOPECOV_TEST_GCC}
        -DGXX=${CMAKE_CXX_COMPILER}
        -DGCOV=${SCOPECOV_TEST_GCOV}
        -DDOCTEST=${PROJECT_SOURCE_DIR}/tests/third_party
        -DFIXTURES=${PROJECT_SOURCE_DIR}/tests/fixtures
        -DWORK=${CMAKE_CURRENT_BINARY_DIR}/run
        -P ${CMAKE_CURRENT_SOURCE_DIR}/run.cmake)

# Condition coverage (-fcondition-coverage) needs GCC 14.
if(CMAKE_CXX_COMPILER_VERSION VERSION_LESS 14)
    message(STATUS "scopecov: GCC < 14, condition coverage test skipped")
    return()
endif()
add_test(NAME integration.conditions
    COMMAND ${CMAKE_COMMAND}
        -DSCOPECOV=$<TARGET_FILE:scopecov>
        -DGCC=${SCOPECOV_TEST_GCC}
        -DGXX=${CMAKE_CXX_COMPILER}
        -DGCOV=${SCOPECOV_TEST_GCOV}
        -DDOCTEST=${PROJECT_SOURCE_DIR}/tests/third_party
        -DFIXTURES=${PROJECT_SOURCE_DIR}/tests/fixtures
        -DWORK=${CMAKE_CURRENT_BINARY_DIR}/conditions
        -P ${CMAKE_CURRENT_SOURCE_DIR}/conditions.cmake)

# A target without a file system: gcov streams (GCC >= 12, here with conditions).
add_test(NAME integration.remote
    COMMAND ${CMAKE_COMMAND}
        -DSCOPECOV=$<TARGET_FILE:scopecov>
        -DGCC=${SCOPECOV_TEST_GCC}
        -DGCOV=${SCOPECOV_TEST_GCOV}
        -DTARGET=${PROJECT_SOURCE_DIR}/target
        -DFIXTURES=${PROJECT_SOURCE_DIR}/tests/fixtures
        -DWORK=${CMAKE_CURRENT_BINARY_DIR}/remote
        -P ${CMAKE_CURRENT_SOURCE_DIR}/remote.cmake)
