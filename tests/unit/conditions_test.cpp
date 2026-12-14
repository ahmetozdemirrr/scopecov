#include "aggregate/merge.hpp"
#include "aggregate/runs.hpp"
#include "aggregate/summary.hpp"
#include "collect/gcov.hpp"
#include "parse/gcov_json.hpp"
#include "report/json.hpp"
#include "report/terminal.hpp"
#include "support/json.hpp"

#include <doctest/doctest.h>

#include <sstream>

using namespace scopecov;

namespace {

// a && b on line 3; c on line 5, never reached.
FileCoverage decisions(std::vector<unsigned> a_b_not_true, std::vector<unsigned> a_b_not_false) {
    Line three{3, 1, {}};
    three.conditions.push_back({4, std::move(a_b_not_true), std::move(a_b_not_false)});
    Line five{5, 0, {}};
    five.conditions.push_back({2, {0}, {0}});
    return {"/w/a.c", {three, five}, {}};
}

} // namespace

TEST_CASE("gcov json: reads conditions (gcov -g)") {
    const std::string text =
        R"j({"current_working_directory": "/w", "files": [{"file": "a.c", "functions": [],)j"
        R"j( "lines": [{"line_number": 3, "count": 1, "branches": [], "conditions": [)j"
        R"j({"count": 4, "covered": 1, "not_covered_true": [1], "not_covered_false": [1, 0]}]}]}]})j";
    const auto files = parse_gcov_json(text);
    REQUIRE(files.at(0).lines.at(0).conditions.size() == 1);
    const Condition &decision = files[0].lines[0].conditions[0];
    CHECK(decision.outcomes == 4);
    CHECK(decision.not_true == std::vector<unsigned>{1});
    CHECK(decision.not_false == std::vector<unsigned>{0, 1});
    CHECK(decision.covered() == 1);
}

TEST_CASE("conditions: an outcome covered by either side is covered") {
    const auto merged = merge({decisions({1}, {0, 1}), decisions({0, 1}, {1})});
    REQUIRE(merged.size() == 1);
    const Condition &decision = merged[0].lines[0].conditions[0];
    CHECK(decision.not_true == std::vector<unsigned>{1});
    CHECK(decision.not_false == std::vector<unsigned>{1});
    CHECK(decision.covered() == 2);
    const Summary summary = summarize(merged[0]);
    CHECK(summary.conditions.covered == 2);
    CHECK(summary.conditions.total == 6);
}

TEST_CASE("conditions: a side without condition data adds none") {
    FileCoverage plain{"/w/a.c", {{3, 2, {}}}, {}};
    const auto merged = merge({plain, decisions({}, {1})});
    CHECK(merged[0].lines[0].conditions.size() == 1);
    CHECK(merged[0].lines[0].count == 3);
}

TEST_CASE("conditions: per test and combined in the reports") {
    const TargetCoverage none{"a.c", true, decisions({0, 1}, {0, 1})};
    const std::vector<TestRun> runs{
        {"tt", 0, {{"a.c", true, decisions({}, {0, 1})}}},
        {"ft", 0, {{"a.c", true, decisions({0, 1}, {1})}}},
    };
    const auto targets = combine({none}, runs);
    std::ostringstream out;
    write_terminal(out, targets, runs);
    const std::string text = out.str();
    CHECK(text.find("  conditions         3/6   50.0%\n") != std::string::npos);
    CHECK(
        text.find("  conditions not covered\n    line 3: #1 false\n    line 5: #0 true/false\n") !=
        std::string::npos);
    CHECK(text.find("    tt                                   1/2 lines  2/6 conditions\n") !=
          std::string::npos);
    CHECK(text.find("    ft                                   1/2 lines  1/6 conditions\n") !=
          std::string::npos);

    std::ostringstream json_out;
    write_json(json_out, targets, runs);
    const json::Value report = json::parse(json_out.str());
    const json::Value &target = json::as_array(json::at(report, "targets")).at(0);
    const json::Value &summary = json::at(json::at(target, "summary"), "conditions");
    CHECK(json::as_uint(json::at(summary, "covered")) == 3);
    const json::Value &line = json::as_array(json::at(target, "lines")).at(0);
    const json::Value &decision = json::as_array(json::at(line, "conditions")).at(0);
    CHECK(json::as_uint(json::at(decision, "outcomes")) == 4);
    CHECK(json::as_uint(json::at(decision, "covered")) == 3);
    CHECK(json::as_array(json::at(decision, "not_false")).size() == 1);
}

TEST_CASE("conditions: no row without condition data") {
    std::ostringstream out;
    write_terminal(out, {{"a.c", true, {"/w/a.c", {{1, 1, {}}}, {}}}});
    CHECK(out.str().find("conditions") == std::string::npos);
}

TEST_CASE("gcov version") {
    CHECK(parse_gcov_version("gcov (Ubuntu 14.2.0-4ubuntu2~24.04) 14.2.0\nCopyright\n") == 14);
    CHECK(parse_gcov_version("gcov (Rev6, Built by MSYS2 project) 16.2.0\r\n") == 16);
    CHECK(parse_gcov_version("gcov (GCC) 9.4.0") == 9);
    CHECK(parse_gcov_version("Apple LLVM version 15") == 0);
    CHECK(parse_gcov_version("") == 0);
}
