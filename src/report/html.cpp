#include "report/html.hpp"

#include "aggregate/summary.hpp"
#include "report/format.hpp"

#include <algorithm>
#include <format>
#include <map>
#include <string_view>

namespace scopecov {

namespace {

constexpr std::string_view style = R"(
body { font: 14px/1.4 system-ui, sans-serif; margin: 2em; color: #1b1f24; }
h1 { font-size: 1.4em; } h2 { font-size: 1.15em; margin-top: 2em; }
.path, .meta { color: #57606a; }
table { border-collapse: collapse; }
.summary td, .summary th { padding: 2px 12px 2px 0; text-align: right; }
.summary td:first-child, .summary th:first-child { text-align: left; }
.warn { background: #fff8c5; border: 1px solid #d4a72c; padding: 6px 10px; }
.src { font: 12px/1.5 ui-monospace, Consolas, monospace; width: 100%; margin-top: 1em; }
.src td { padding: 0 8px; vertical-align: top; white-space: pre; }
.src .n, .src .c, .src .k { text-align: right; color: #57606a; user-select: none; }
.src tr.hit td.code { background: #dafbe1; }
.src tr.part td.code { background: #fff8c5; }
.src tr.miss td.code { background: #ffebe9; }
.src tr.out td { color: #8c959f; }
)";

std::string escaped(std::string_view text) {
    std::string out;
    for (const char c : text) {
        switch (c) {
        case '&':
            out += "&amp;";
            break;
        case '<':
            out += "&lt;";
            break;
        case '>':
            out += "&gt;";
            break;
        case '"':
            out += "&quot;";
            break;
        default:
            out += c;
        }
    }
    return out;
}

std::vector<std::string_view> lines_of(std::string_view text) {
    std::vector<std::string_view> lines;
    while (!text.empty()) {
        const std::size_t end = text.find('\n');
        std::string_view line = text.substr(0, end);
        if (line.ends_with('\r')) {
            line.remove_suffix(1);
        }
        lines.push_back(line);
        text.remove_prefix(end == std::string_view::npos ? text.size() : end + 1);
    }
    return lines;
}

std::string cell(const Ratio &ratio) {
    return ratio.total == 0 ? "<td>-</td>"
                            : std::format("<td>{}/{} &nbsp;{}</td>", ratio.covered, ratio.total,
                                          percent(ratio));
}

void write_summary_row(std::ostream &out, const std::string &name, const Summary &s) {
    out << "<tr><td>" << name << "</td>" << cell(s.lines) << cell(s.branches)
        << cell(s.functions) << cell(s.conditions) << "</tr>\n";
}

constexpr std::string_view summary_head =
    "<table class=\"summary\"><tr><th></th><th>lines</th><th>branches</th><th>functions</th>"
    "<th>conditions</th></tr>\n";

// "hit", "part" (a branch or condition outcome not covered) or "miss".
std::string_view state(const Line &line) {
    if (line.count == 0) {
        return "miss";
    }
    const bool branch_missing = std::ranges::find(line.branches, Count{0}) != line.branches.end();
    const bool condition_missing = std::ranges::any_of(
        line.conditions, [](const Condition &d) { return d.covered() < d.outcomes; });
    return branch_missing || condition_missing ? "part" : "hit";
}

std::string tooltip(const Line &line, const std::vector<TestRun> &runs) {
    std::string text = std::format("executed {} times", line.count);
    if (!line.branches.empty()) {
        const auto taken = std::ranges::count_if(line.branches, [](Count c) { return c > 0; });
        text += std::format("; branches {}/{}", taken, line.branches.size());
    }
    for (const Condition &decision : line.conditions) {
        if (decision.covered() < decision.outcomes) {
            text += "; conditions not covered: " + missing_outcomes(decision);
        }
    }
    if (!line.tests.empty()) {
        text += "; tests:";
        for (const unsigned test : line.tests) {
            text += ' ' + runs[test].name + (test == line.tests.back() ? "" : ",");
        }
    }
    return escaped(text);
}

void write_tests(std::ostream &out, const TargetCoverage &target, const std::vector<TestRun> &runs,
                 std::size_t index) {
    std::vector<std::size_t> lines(runs.size());
    for (const Line &line : target.file.lines) {
        for (const unsigned test : line.tests) {
            ++lines[test];
        }
    }
    const auto used = std::ranges::count_if(lines, [](std::size_t n) { return n > 0; });
    out << "<details><summary>" << used << " of " << runs.size()
        << " tests executed this target</summary>\n<table class=\"summary\"><tr><th>test</th>"
           "<th>lines</th><th>conditions</th><th>exit</th></tr>\n";
    for (std::size_t r = 0; r < runs.size(); ++r) {
        if (lines[r] == 0) {
            continue;
        }
        Ratio conditions;
        if (index < runs[r].targets.size()) {
            conditions = summarize(runs[r].targets[index].file).conditions;
        }
        out << "<tr><td>" << escaped(runs[r].name) << "</td><td>" << lines[r] << '/'
            << target.file.lines.size() << "</td>"
            << (conditions.total ? std::format("<td>{}/{}</td>", conditions.covered,
                                               conditions.total)
                                 : "<td>-</td>")
            << "<td>" << runs[r].status << "</td></tr>\n";
    }
    out << "</table></details>\n";
}

void write_source(std::ostream &out, const TargetCoverage &target,
                  const std::vector<TestRun> &runs, const SourceReader &read_source) {
    const std::vector<Line> &covered = target.file.lines;
    if (covered.empty()) {
        return;
    }
    const std::optional<std::string> text = read_source(target.file.path);
    if (!text) {
        out << "<p class=\"meta\">source not readable: " << escaped(target.file.path) << "</p>\n";
        return;
    }
    const std::vector<std::string_view> source = lines_of(*text);
    std::map<unsigned, const Line *> by_number;
    for (const Line &line : covered) {
        by_number[line.number] = &line;
    }
    constexpr unsigned context = 3;
    const unsigned first = covered.front().number > context ? covered.front().number - context : 1;
    const auto last = std::min<std::size_t>(source.size(), covered.back().number + context);
    out << "<table class=\"src\"><tr><th class=\"n\">line</th><th class=\"c\">count</th>"
           "<th class=\"k\">tests</th><th></th></tr>\n";
    for (std::size_t number = first; number <= last; ++number) {
        const auto it = by_number.find(static_cast<unsigned>(number));
        const std::string code = escaped(source[number - 1]);
        if (it == by_number.end()) {
            out << "<tr class=\"out\"><td class=\"n\">" << number
                << "</td><td class=\"c\"></td><td class=\"k\"></td><td class=\"code\">" << code
                << "</td></tr>\n";
            continue;
        }
        const Line &line = *it->second;
        out << "<tr class=\"" << state(line) << "\" title=\"" << tooltip(line, runs)
            << "\"><td class=\"n\">" << number << "</td><td class=\"c\">" << line.count
            << "</td><td class=\"k\">" << (line.tests.empty() ? "" : std::to_string(line.tests.size()))
            << "</td><td class=\"code\">" << code << "</td></tr>\n";
    }
    out << "</table>\n";
}

} // namespace

void write_html(std::ostream &out, const std::vector<TargetCoverage> &targets,
                const std::vector<TestRun> &runs, const SourceReader &read_source) {
    out << "<!DOCTYPE html>\n<html lang=\"en\"><head><meta charset=\"utf-8\">"
           "<title>scopecov report</title><style>"
        << style << "</style></head><body>\n<h1>scopecov report</h1>\n";
    if (!runs.empty()) {
        const auto failed =
            std::ranges::count_if(runs, [](const TestRun &run) { return run.status != 0; });
        out << "<p class=\"meta\">" << runs.size() << " tests run"
            << (failed ? std::format(", {} exited with an error", failed) : std::string()) << "</p>\n";
    }
    out << summary_head;
    for (std::size_t t = 0; t < targets.size(); ++t) {
        write_summary_row(out,
                          std::format("<a href=\"#t{}\">{}</a>", t, escaped(targets[t].label)),
                          summarize(targets[t].file));
    }
    out << "</table>\n";
    for (std::size_t t = 0; t < targets.size(); ++t) {
        const TargetCoverage &target = targets[t];
        out << "<h2 id=\"t" << t << "\">" << escaped(target.label) << "</h2>\n<p class=\"path\">"
            << escaped(target.file.path) << "</p>\n";
        if (!target.has_data) {
            out << "<p class=\"warn\">No coverage data: no instrumented object compiled this "
                   "file.</p>\n";
            continue;
        }
        if (target.stale) {
            out << "<p class=\"warn\">Stale: the source changed after it was compiled. Rebuild; "
                   "the lines below may not match.</p>\n";
        }
        out << summary_head;
        write_summary_row(out, "", summarize(target.file));
        out << "</table>\n";
        if (!runs.empty()) {
            write_tests(out, target, runs, t);
        }
        write_source(out, target, runs, read_source);
    }
    out << "</body></html>\n";
}

} // namespace scopecov
