#include "support/yaml.hpp"

#include <doctest/doctest.h>

using namespace scopecov;

namespace {

const yaml::Mapping &map(const yaml::Node &node) { return std::get<yaml::Mapping>(node.data); }
const yaml::Sequence &seq(const yaml::Node &node) { return std::get<yaml::Sequence>(node.data); }
const std::string &str(const yaml::Node &node) { return std::get<std::string>(node.data); }

} // namespace

TEST_CASE("yaml: nested mappings, block and flow sequences, comments") {
    const yaml::Node root = yaml::parse(R"y(# a comment
build:
  dir: build   # trailing comment
  gcov: "gcov-14"
tests:
  - ctest: unit
    framework: doctest
    cases: [a, 'b, c', "d#e"]
  - plain
scope:
- src/a.c:10-20@f
- file: 'C:/x/b.c'
)y");
    const yaml::Mapping &top = map(root);
    REQUIRE(top.size() == 3);
    CHECK(top[0].first == "build");
    CHECK(str(map(top[0].second)[0].second) == "build");
    CHECK(str(map(top[0].second)[1].second) == "gcov-14");

    const yaml::Sequence &tests = seq(top[1].second);
    REQUIRE(tests.size() == 2);
    const yaml::Mapping &first = map(tests[0]);
    REQUIRE(first.size() == 3);
    CHECK(str(first[1].second) == "doctest");
    const yaml::Sequence &cases = seq(first[2].second);
    REQUIRE(cases.size() == 3);
    CHECK(str(cases[1]) == "b, c");
    CHECK(str(cases[2]) == "d#e");
    CHECK(str(tests[1]) == "plain");
    CHECK(tests[1].line == 9);

    const yaml::Sequence &scope = seq(top[2].second);
    REQUIRE(scope.size() == 2);
    CHECK(str(scope[0]) == "src/a.c:10-20@f");
    CHECK(str(map(scope[1])[0].second) == "C:/x/b.c");
}

TEST_CASE("yaml: quoted scalars") {
    const yaml::Node root = yaml::parse("a: 'it''s'\nb: \"x\\ty\"\nc: \"\"\n");
    CHECK(str(map(root)[0].second) == "it's");
    CHECK(str(map(root)[1].second) == "x\ty");
    CHECK(str(map(root)[2].second).empty());
}

TEST_CASE("yaml: unsupported or malformed input names its line") {
    CHECK_THROWS_WITH_AS(yaml::parse("a: 1\na: 2\n"), "YAML line 2: duplicate key 'a'",
                         yaml::Error);
    CHECK_THROWS_WITH_AS(yaml::parse("a: &x 1\n"), "YAML line 1: '&' is not supported",
                         yaml::Error);
    CHECK_THROWS_WITH_AS(yaml::parse("a:\n\tb: 1\n"),
                         "YAML line 2: tabs are not allowed for indentation", yaml::Error);
    CHECK_THROWS_AS(yaml::parse("a: 1\n  b: 2\n"), yaml::Error);
    CHECK_THROWS_AS(yaml::parse("a: 'open\n"), yaml::Error);
    CHECK_THROWS_AS(yaml::parse("---\na: 1\n"), yaml::Error);
}
