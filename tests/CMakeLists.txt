# CLI smoke tests
add_test(NAME cli.version COMMAND scopecov --version)
set_tests_properties(cli.version PROPERTIES
    PASS_REGULAR_EXPRESSION "^scopecov ${PROJECT_VERSION}\n$")

add_test(NAME cli.help COMMAND scopecov --help)
set_tests_properties(cli.help PROPERTIES PASS_REGULAR_EXPRESSION "^Usage: scopecov")

add_test(NAME cli.unknown_option COMMAND scopecov --bogus)
set_tests_properties(cli.unknown_option PROPERTIES WILL_FAIL TRUE)

# Module dependency rule of src/README.md
add_test(NAME module_deps
    COMMAND ${CMAKE_COMMAND} -DSRC=${PROJECT_SOURCE_DIR}/src
            -P ${PROJECT_SOURCE_DIR}/scripts/check_module_deps.cmake)

add_subdirectory(unit)
add_subdirectory(integration)
