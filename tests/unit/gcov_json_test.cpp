#include "parse/gcov_json.hpp"

#include <doctest/doctest.h>

using namespace scopecov;

TEST_CASE("gcov json: reads files, lines, branches and functions") {
    const std::string text =
        R"j({"format_version": "2", "current_working_directory": "/work/build", "files": [)j"
        R"j({"file": "../src/a.c", "functions": [{"name": "_Z1fv", "demangled_name": "f()",)j"
        R"j( "start_line": 2, "end_line": 5, "execution_count": 3}],)j"
        R"j( "lines": [{"line_number": 3, "count": 3, "branches": [{"count": 3}, {"count": 0}]},)j"
        R"j( {"line_number": 4, "count": 0, "branches": []}]}]})j"
        "\n\n"
        R"j({"current_working_directory": "/work", "files": [{"file": "/abs/b.c",)j"
        R"( "functions": [], "lines": []}]})"
        "\n";
    const std::vector<FileCoverage> files = parse_gcov_json(text);
    REQUIRE(files.size() == 2);
    CHECK(files[0].path == "/work/src/a.c");
    REQUIRE(files[0].lines.size() == 2);
    CHECK(files[0].lines[0].number == 3);
    CHECK(files[0].lines[0].branches == std::vector<Count>{3, 0});
    REQUIRE(files[0].functions.size() == 1);
    CHECK(files[0].functions[0].name == "f()");
    CHECK(files[0].functions[0].last_line == 5);
    CHECK(files[1].path == "/abs/b.c");
}
