#include "aggregate/merge.hpp"
#include "aggregate/summary.hpp"

#include <doctest/doctest.h>

using namespace scopecov;

TEST_CASE("merge: sums a file compiled into several objects") {
    const std::vector<FileCoverage> files = {
        {"/w/h.h", {{7, 1, {1, 0}}, {3, 0, {}}}, {{"f", 3, 7, 1}}},
        {"/w/a.c", {{1, 1, {}}}, {}},
        {"/w/h.h", {{7, 2, {0, 4, 5}}}, {{"f", 3, 7, 2}, {"g", 9, 9, 0}}},
    };
    const std::vector<FileCoverage> merged = merge(files);
    REQUIRE(merged.size() == 2);
    const FileCoverage &header = merged[0];
    REQUIRE(header.lines.size() == 2);
    CHECK(header.lines[0].number == 3);
    CHECK(header.lines[1].count == 3);
    CHECK(header.lines[1].branches == std::vector<Count>{1, 4, 5});
    REQUIRE(header.functions.size() == 2);
    CHECK(header.functions[0].count == 3);
}

TEST_CASE("summary: counts executed lines, branches and functions") {
    const FileCoverage file{"/w/a.c", {{1, 2, {1, 0}}, {2, 0, {0, 0}}}, {{"f", 1, 2, 2}}};
    Summary total = summarize(file);
    CHECK(total.lines.covered == 1);
    CHECK(total.lines.total == 2);
    CHECK(total.branches.covered == 1);
    CHECK(total.branches.total == 4);
    CHECK(total.functions.covered == 1);
    total += summarize(file);
    CHECK(total.lines.total == 4);
}
