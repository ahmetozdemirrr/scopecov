#include "aggregate/runs.hpp"
#include "report/json.hpp"
#include "report/terminal.hpp"
#include "support/json.hpp"

#include <doctest/doctest.h>

#include <sstream>

using namespace scopecov;

namespace {

// Lines 1-3 of a.c and a function f; nothing executed.
TargetCoverage baseline() {
    return {"a.c", true, {"/w/a.c", {{1, 0, {0, 0}}, {2, 0, {}}, {3, 0, {}}}, {{"f", 1, 3, 0}}}};
}

std::vector<TestRun> two_runs() {
    return {
        {"one", 0, {{"a.c", true, {"/w/a.c", {{1, 2, {1, 1}}, {2, 2, {}}}, {{"f", 1, 3, 2}}}}}},
        {"two \"q\"",
         3,
         {{"a.c", true, {"/w/a.c", {{1, 1, {0, 1}}, {3, 1, {}}}, {{"f", 1, 3, 1}}}}}},
    };
}

} // namespace

TEST_CASE("combine: adds counts and records which test executed each line") {
    const auto targets = combine({baseline()}, two_runs());
    REQUIRE(targets.size() == 1);
    const auto &lines = targets[0].file.lines;
    REQUIRE(lines.size() == 3);
    CHECK(lines[0].count == 3);
    CHECK(lines[0].branches == std::vector<Count>{1, 2});
    CHECK(lines[0].tests == std::vector<unsigned>{0, 1});
    CHECK(lines[1].tests == std::vector<unsigned>{0});
    CHECK(lines[2].tests == std::vector<unsigned>{1});
    CHECK(targets[0].file.functions[0].count == 3);
}

TEST_CASE("combine: a run without data for a target adds nothing") {
    const std::vector<TestRun> runs{{"none", 0, {{"a.c", false, {"/w/a.c", {}, {}}}}}};
    const auto targets = combine({baseline()}, runs);
    CHECK(targets[0].file.lines[0].count == 0);
    CHECK(targets[0].file.lines[0].tests.empty());
}

TEST_CASE("terminal: tests per target and per line") {
    const auto runs = two_runs();
    std::vector<TestRun> with_idle = runs;
    with_idle.push_back({"idle", 0, {{"a.c", false, {"/w/a.c", {}, {}}}}});
    std::ostringstream out;
    write_terminal(out, combine({baseline()}, with_idle), with_idle, true);
    const std::string text = out.str();
    CHECK(text.find("  tests\n    one                                  2/3 lines\n") !=
          std::string::npos);
    CHECK(text.find("    two \"q\"                              2/3 lines  exit 3\n") !=
          std::string::npos);
    CHECK(text.find("    (1 other test executed none of it)\n") != std::string::npos);
    CHECK(text.find("     1         3  one, two \"q\"\n") != std::string::npos);
    CHECK(text.find("     3         1  two \"q\"\n") != std::string::npos);
}

TEST_CASE("json report: parses back with tests, lines and functions") {
    const auto runs = two_runs();
    std::ostringstream out;
    write_json(out, combine({baseline()}, runs), runs);
    const json::Value report = json::parse(out.str());
    CHECK(json::as_uint(json::at(report, "format")) == 1);
    const auto &tests = json::as_array(json::at(report, "tests"));
    REQUIRE(tests.size() == 2);
    CHECK(json::as_string(json::at(tests[1], "name")) == "two \"q\"");
    CHECK(json::as_uint(json::at(tests[1], "status")) == 3);
    const auto &target = json::as_array(json::at(report, "targets")).at(0);
    CHECK(json::as_string(json::at(target, "path")) == "/w/a.c");
    CHECK(json::as_bool(json::at(target, "has_data")));
    const auto &summary = json::at(json::at(target, "summary"), "lines");
    CHECK(json::as_uint(json::at(summary, "covered")) == 3);
    CHECK(json::as_uint(json::at(summary, "total")) == 3);
    const auto &line = json::as_array(json::at(target, "lines")).at(0);
    CHECK(json::as_uint(json::at(line, "count")) == 3);
    CHECK(json::as_array(json::at(line, "tests")).size() == 2);
    CHECK(json::as_array(json::at(line, "branches")).size() == 2);
    const auto &function = json::as_array(json::at(target, "functions")).at(0);
    CHECK(json::as_string(json::at(function, "name")) == "f");
}
