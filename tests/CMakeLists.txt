# Smoke tests of the CLI. Unit tests wait for the test framework decision
# (docs/decisions/0003-test-framework.md).
add_test(NAME cli.version COMMAND scopecov --version)
set_tests_properties(cli.version PROPERTIES
    PASS_REGULAR_EXPRESSION "^scopecov ${PROJECT_VERSION}\n$")

add_test(NAME cli.help COMMAND scopecov --help)
set_tests_properties(cli.help PROPERTIES PASS_REGULAR_EXPRESSION "^Usage: scopecov")

add_test(NAME cli.unknown_option COMMAND scopecov --bogus)
set_tests_properties(cli.unknown_option PROPERTIES WILL_FAIL TRUE)
