#include "aggregate/runs.hpp"
#include "report/html.hpp"
#include "report/json.hpp"
#include "report/terminal.hpp"
#include "scope/target.hpp"

#include <doctest/doctest.h>

#include <sstream>

using namespace scopecov;

namespace {

bool has(const std::string &text, const std::string &part) {
    return text.find(part) != std::string::npos;
}

// Lines 2-4 of a 6-line file: 2 covered, 3 partly (a branch never taken), 4 not.
TargetCoverage target() {
    return {"a.c<x>", true, {"/w/a.c", {{2, 1, {}}, {3, 1, {1, 0}}, {4, 0, {}}}, {{"f", 2, 4, 1}}}};
}

const SourceReader source = [](const std::string &path) -> std::optional<std::string> {
    if (path != "/w/a.c") {
        return std::nullopt;
    }
    return std::string("// 1\nint f(int x) {\n  if (x < 1 && x > -1)\n    return 0;\n  return 1;\n}\n");
};

} // namespace

TEST_CASE("html: summary, marked source lines, escaping") {
    std::ostringstream out;
    const std::vector<TestRun> runs{{"t<1>", 3, {target()}}};
    write_html(out, combine({target()}, runs), runs, source);
    const std::string html = out.str();
    CHECK(html.starts_with("<!DOCTYPE html>"));
    CHECK(has(html, "<a href=\"#t0\">a.c&lt;x&gt;</a>"));
    CHECK(has(html, "1 tests run, 1 exited with an error"));
    CHECK(has(html, "<tr class=\"hit\" title=\"executed 2 times; tests: t&lt;1&gt;\">"
                    "<td class=\"n\">2</td>"));
    CHECK(has(html, "<tr class=\"part\" title=\"executed 2 times; branches 1/2; tests: "));
    CHECK(has(html, "<tr class=\"miss\" title=\"executed 0 times\"><td class=\"n\">4</td>"));
    CHECK(has(html, "<td class=\"code\">  if (x &lt; 1 &amp;&amp; x &gt; -1)</td>"));
    CHECK(has(html, "<tr class=\"out\"><td class=\"n\">5</td>")); // context after the target
    CHECK(has(html, "<tr><td>t&lt;1&gt;</td><td>2/3</td><td>-</td><td>3</td></tr>"));
    CHECK_FALSE(has(html, "<script"));
}

TEST_CASE("html: no data, stale, unreadable source") {
    TargetCoverage stale = target();
    stale.stale = true;
    stale.file.path = "/w/gone.c";
    std::ostringstream out;
    write_html(out, {stale, {"b.c", false, {"/w/b.c", {}, {}}}}, {}, source);
    const std::string html = out.str();
    CHECK(has(html, "Stale: the source changed"));
    CHECK(has(html, "source not readable: /w/gone.c"));
    CHECK(has(html, "No coverage data"));
}

TEST_CASE("stale: matched by a trailing part of the path") {
    std::vector<TargetCoverage> targets{target(), {"b", true, {"/w/sub/b.c", {}, {}}},
                                        {"c", true, {"/w/xb.c", {}, {}}}};
    mark_stale(targets, {"sub\\b.c", "./a.c"});
    CHECK(targets[0].stale);
    CHECK(targets[1].stale);
    CHECK_FALSE(targets[2].stale); // "b.c" must not match "xb.c"
    std::vector<TargetCoverage> absolute{target()};
    mark_stale(absolute, {"/w/a.c"});
    CHECK(absolute[0].stale);

    std::ostringstream terminal;
    write_terminal(terminal, targets);
    CHECK(has(terminal.str(), "a.c<x>\n  STALE: the source changed"));
    std::ostringstream json;
    write_json(json, targets, {});
    CHECK(has(json.str(), R"("has_data":true,"stale":true)"));
}
