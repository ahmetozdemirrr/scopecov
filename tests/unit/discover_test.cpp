#include "discover/cases.hpp"
#include "discover/ctest.hpp"

#include <doctest/doctest.h>

#include <stdexcept>

using namespace scopecov;

TEST_CASE("ctest: tests with command, working directory and environment") {
    const auto tests = parse_ctest_json(R"j({
  "kind": "ctestInfo", "version": {"major": 1, "minor": 0},
  "tests": [
    {"name": "unit", "command": ["/b/unit", "--x"],
     "properties": [{"name": "WORKING_DIRECTORY", "value": "/b/t"},
                    {"name": "ENVIRONMENT", "value": ["A=1", "B=x=y"]},
                    {"name": "LABELS", "value": ["fast"]}]},
    {"name": "missing"},
    {"name": "plain", "command": ["/b/plain"]}
  ]
})j");
    REQUIRE(tests.size() == 2);
    CHECK(tests[0].name == "unit");
    CHECK(tests[0].command.line == join({"/b/unit", "--x"}));
    CHECK(tests[0].command.cwd == "/b/t");
    REQUIRE(tests[0].command.env.size() == 2);
    CHECK(tests[0].command.env[1].first == "B");
    CHECK(tests[0].command.env[1].second == "x=y");
    CHECK(tests[1].command.cwd.empty());
    CHECK(parse_ctest_json(R"({"tests": []})").empty());
    CHECK_THROWS_AS(parse_ctest_json("{"), std::runtime_error);
}

TEST_CASE("cases: framework names") {
    CHECK(parse_framework("doctest") == Framework::doctest);
    CHECK(parse_framework("gtest") == Framework::gtest);
    CHECK(parse_framework("catch2") == Framework::catch2);
    CHECK_FALSE(parse_framework("Catch2"));
}

TEST_CASE("cases: doctest listing") {
    const auto names =
        parse_case_list(Framework::doctest, "[doctest] listing all test case names\r\n"
                                            "=========================\r\n"
                                            "positive\r\n"
                                            "a, b\r\n"
                                            "=========================\r\n"
                                            "[doctest] unskipped test cases passing the current "
                                            "filters: 2\r\n");
    CHECK(names == std::vector<std::string>{"positive", "a, b"});
}

TEST_CASE("cases: gtest listing") {
    const auto names = parse_case_list(Framework::gtest, "Lexer.\n"
                                                         "  Empty\n"
                                                         "  Number  # GetParam() = 1\n"
                                                         "Typed/0.  # TypeParam = int\n"
                                                         "  Works\n");
    CHECK(names == std::vector<std::string>{"Lexer.Empty", "Lexer.Number", "Typed/0.Works"});
    CHECK(case_arguments(Framework::gtest, "Lexer.Empty") == quote("--gtest_filter=Lexer.Empty"));
}

TEST_CASE("cases: catch2 listing and escaping") {
    const auto names = parse_case_list(Framework::catch2, "first case\nsecond\n\n");
    CHECK(names == std::vector<std::string>{"first case", "second"});
    CHECK(case_arguments(Framework::catch2, "a,b [x]\\") == quote("a\\,b \\[x\\]\\\\"));
}
