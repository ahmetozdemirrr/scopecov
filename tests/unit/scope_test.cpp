#include "scope/target.hpp"

#include <doctest/doctest.h>

#include <stdexcept>

using namespace scopecov;

TEST_CASE("target: parses file, ranges and functions") {
    const Target whole = parse_target("src/a.c");
    CHECK(whole.file == "src/a.c");
    CHECK(whole.ranges.empty());

    const Target both = parse_target("C:/w/a.c:1-3,7@f,g");
    CHECK(both.file == "C:/w/a.c");
    REQUIRE(both.ranges.size() == 2);
    CHECK(both.ranges[0].last == 3);
    CHECK(both.ranges[1].first == 7);
    CHECK(both.functions == std::vector<std::string>{"f", "g"});

    CHECK(parse_target("C:/w/a.c").file == "C:/w/a.c");
    CHECK_THROWS_AS(parse_target("a.c:9-3"), std::invalid_argument);
    CHECK_THROWS_AS(parse_target("a.c@"), std::invalid_argument);
}

TEST_CASE("select: restricts files to the targets") {
    const std::vector<FileCoverage> files = {
        {"/w/a.c",
         {{2, 1, {}}, {3, 1, {1, 0}}, {5, 0, {}}, {9, 0, {}}},
         {{"f", 2, 6, 1}, {"g(int)", 9, 9, 0}}},
    };
    const auto result =
        select(files, {parse_target("a.c:3-5"), parse_target("a.c@g"), parse_target("b.c")}, "/w");
    REQUIRE(result.size() == 3);
    CHECK(result[0].file.lines.size() == 2);
    CHECK(result[0].file.functions.size() == 1);
    REQUIRE(result[1].file.lines.size() == 1);
    CHECK(result[1].file.lines[0].number == 9);
    CHECK_FALSE(result[2].has_data);
    CHECK_THROWS_AS(select(files, {parse_target("a.c@h")}, "/w"), std::runtime_error);
}
