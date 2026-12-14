#include "aggregate/diff.hpp"
#include "parse/report_json.hpp"
#include "report/diff.hpp"
#include "report/json.hpp"
#include "support/json.hpp"

#include <doctest/doctest.h>

#include <sstream>

using namespace scopecov;

namespace {

Line line(unsigned number, Count count, std::vector<unsigned> tests = {}) {
    return {number, count, {}, {}, std::move(tests)};
}

TargetCoverage target(std::string label, std::vector<Line> lines) {
    std::string path = "/p/" + label;
    return {std::move(label), true, {std::move(path), std::move(lines), {}}, false};
}

} // namespace

TEST_CASE("report_json: reads back what write_json wrote") {
    TargetCoverage t = target("a.c", {line(3, 4, {0, 1}), line(5, 0)});
    t.file.lines[0].branches = {3, 1};
    t.file.lines[0].conditions = {{4, {1}, {}}};
    t.file.functions = {{"f", 1, 8, 4}};
    t.stale = true;
    TargetCoverage none{"b.c", false, {"/p/b.c", {}, {}}, false};
    std::ostringstream out;
    write_json(out, {t, none}, {{"x/one", 0, {}}, {"x/two", -1, {}}});

    const SavedReport report = parse_report_json(out.str());
    REQUIRE(report.runs.size() == 2);
    CHECK(report.runs[1].name == "x/two");
    CHECK(report.runs[1].status == -1);
    REQUIRE(report.targets.size() == 2);
    const TargetCoverage &a = report.targets[0];
    CHECK(a.label == "a.c");
    CHECK(a.stale);
    CHECK(a.file.path == "/p/a.c");
    REQUIRE(a.file.lines.size() == 2);
    CHECK(a.file.lines[0].count == 4);
    CHECK(a.file.lines[0].branches == std::vector<Count>{3, 1});
    CHECK(a.file.lines[0].tests == std::vector<unsigned>{0, 1});
    REQUIRE(a.file.lines[0].conditions.size() == 1);
    CHECK(a.file.lines[0].conditions[0].covered() == 3);
    CHECK(a.file.functions[0].name == "f");
    CHECK_FALSE(report.targets[1].has_data);

    CHECK_THROWS_WITH(parse_report_json(R"({"format": 2, "tests": [], "targets": []})"),
                      doctest::Contains("format 2"));
    CHECK_THROWS_AS(parse_report_json("{"), json::Error);
}

TEST_CASE("diff: lines newly covered and no longer covered, tests") {
    const std::vector<TargetCoverage> before{
        target("a.c", {line(1, 1), line(2, 0), line(3, 0), line(4, 2)}),
        target("gone.c", {line(1, 1)}),
    };
    const std::vector<TargetCoverage> after{
        target("a.c", {line(1, 1), line(2, 5), line(3, 1), line(4, 0)}),
        target("new.c", {line(1, 0)}),
    };
    const RunDiff diff =
        diff_runs({{"t1", 0, {}}, {"t2", 0, {}}}, before, {{"t1", 1, {}}, {"t3", 0, {}}}, after);
    CHECK(diff.tests_added == std::vector<std::string>{"t3"});
    CHECK(diff.tests_removed == std::vector<std::string>{"t2"});
    REQUIRE(diff.statuses.size() == 1);
    CHECK(diff.statuses[0].after == 1);
    REQUIRE(diff.targets.size() == 3);
    const TargetDiff &a = diff.targets[0];
    CHECK(a.covered == std::vector<unsigned>{2, 3});
    CHECK(a.uncovered == std::vector<unsigned>{4});
    CHECK_FALSE(a.lines_differ);
    CHECK(diff.targets[1].label == "new.c");
    CHECK_FALSE(diff.targets[1].in_before);
    CHECK(diff.targets[2].label == "gone.c");
    CHECK_FALSE(diff.targets[2].in_after);
    CHECK(diff.lost());

    std::ostringstream out;
    write_diff(out, diff);
    CHECK(out.str() == "tests\n"
                       "  added    t3\n"
                       "  removed  t2\n"
                       "  status   t1: exit 0 -> 1\n"
                       "a.c\n"
                       "  lines              2/4 -> 3/4           +1\n"
                       "  branches           0/0 -> 0/0\n"
                       "  functions          0/0 -> 0/0\n"
                       "  newly covered      2-3\n"
                       "  no longer covered  4\n"
                       "new.c\n"
                       "  only in the new report\n"
                       "gone.c\n"
                       "  only in the old report\n");
}

TEST_CASE("diff: only gains is no loss; changed lines are noted") {
    const RunDiff gain = diff_runs({}, {target("a.c", {line(1, 0), line(2, 1)})}, {},
                                   {target("a.c", {line(1, 1), line(2, 1)})});
    CHECK_FALSE(gain.lost());
    CHECK(gain.targets[0].covered == std::vector<unsigned>{1});

    // Fewer covered branches on a line still executed is a loss too.
    TargetCoverage old_branch = target("a.c", {line(1, 2)});
    old_branch.file.lines[0].branches = {1, 1};
    TargetCoverage new_branch = target("a.c", {line(1, 2)});
    new_branch.file.lines[0].branches = {2, 0};
    CHECK(diff_runs({}, {old_branch}, {}, {new_branch}).lost());

    const RunDiff moved = diff_runs({}, {target("a.c", {line(1, 1), line(2, 1)})}, {},
                                    {target("a.c", {line(1, 1), line(3, 1)})});
    CHECK(moved.targets[0].lines_differ);
    CHECK(moved.targets[0].covered == std::vector<unsigned>{3});
    CHECK(moved.targets[0].uncovered == std::vector<unsigned>{2});
    std::ostringstream out;
    write_diff(out, moved);
    CHECK(out.str().find("NOTE: the executable lines differ") != std::string::npos);
}
