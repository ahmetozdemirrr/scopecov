#include "report/terminal.hpp"

#include <doctest/doctest.h>

#include <sstream>

using namespace scopecov;

TEST_CASE("terminal: ratios, uncovered runs and total") {
    const FileCoverage file{"/w/a.c",
                            {{2, 1, {1, 0}}, {5, 0, {}}, {7, 0, {}}, {8, 3, {}}, {12, 0, {}}},
                            {{"f", 2, 12, 1}}};
    std::ostringstream out;
    write_terminal(out, {{"a.c", true, file}, {"b.c", false, {"/w/b.c", {}, {}}}});
    const std::string text = out.str();
    CHECK(text.find("a.c\n  lines              2/5   40.0%\n") != std::string::npos);
    CHECK(text.find("  branches           1/2   50.0%\n") != std::string::npos);
    CHECK(text.find("  uncovered  5-7, 12\n") != std::string::npos);
    CHECK(text.find("no coverage data") != std::string::npos);
    CHECK(text.find("total\n") != std::string::npos);
}

TEST_CASE("terminal: the total counts a line shared by two targets once") {
    const FileCoverage whole{"/w/a.c", {{1, 1, {}}, {2, 0, {}}}, {{"f", 1, 2, 1}}};
    const FileCoverage part{"/w/a.c", {{2, 0, {}}}, {{"f", 1, 2, 1}}};
    std::ostringstream out;
    write_terminal(out, {{"a.c", true, whole}, {"a.c:2", true, part}});
    CHECK(out.str().find("total\n  lines              1/2   50.0%\n") != std::string::npos);
    CHECK(out.str().find("  functions          1/1  100.0%\n") != std::string::npos);
}
