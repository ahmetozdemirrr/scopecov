#include "report/terminal.hpp"

#include "aggregate/merge.hpp"
#include "aggregate/summary.hpp"

#include <algorithm>
#include <format>
#include <string>

namespace scopecov {

namespace {

void write_ratio(std::ostream &out, std::string_view name, const Ratio &ratio) {
    const std::string percent =
        ratio.total == 0 ? "-"
                         : std::format("{:.1f}%", static_cast<double>(ratio.covered) * 100.0 /
                                                      static_cast<double>(ratio.total));
    out << std::format("  {:<10}{:>12}{:>8}\n", name,
                       std::format("{}/{}", ratio.covered, ratio.total), percent);
}

void write_summary(std::ostream &out, const Summary &summary) {
    write_ratio(out, "lines", summary.lines);
    write_ratio(out, "branches", summary.branches);
    write_ratio(out, "functions", summary.functions);
    if (summary.conditions.total > 0) {
        write_ratio(out, "conditions", summary.conditions);
    }
}

// "#0 false, #1 true/false": the outcomes of a decision not covered.
std::string missing_outcomes(const Condition &decision) {
    std::vector<unsigned> conditions = decision.not_true;
    conditions.insert(conditions.end(), decision.not_false.begin(), decision.not_false.end());
    std::ranges::sort(conditions);
    const auto [last, end] = std::ranges::unique(conditions);
    conditions.erase(last, end);
    std::string text;
    for (const unsigned c : conditions) {
        const bool t = std::ranges::binary_search(decision.not_true, c);
        const bool f = std::ranges::binary_search(decision.not_false, c);
        text += std::format("{}#{} {}", text.empty() ? "" : ", ", c,
                            t && f ? "true/false"
                            : t    ? "true"
                                   : "false");
    }
    return text;
}

// Each line with condition outcomes not covered, and which.
void write_conditions(std::ostream &out, const FileCoverage &file) {
    bool first = true;
    for (const Line &line : file.lines) {
        std::string text;
        for (const Condition &decision : line.conditions) {
            if (decision.covered() < decision.outcomes) {
                text += (text.empty() ? "" : "; ") + missing_outcomes(decision);
            }
        }
        if (!text.empty()) {
            out << (first ? "  conditions not covered\n" : "") << "    line " << line.number << ": "
                << text << '\n';
            first = false;
        }
    }
}

// Runs of unexecuted lines, "5-7, 12"; a run ends at an executed line only, so
// that lines without code do not split it.
std::string uncovered(const FileCoverage &file) {
    std::string text;
    const Line *first = nullptr;
    const Line *last = nullptr;
    const auto flush = [&] {
        if (first) {
            text += text.empty() ? "" : ", ";
            text += first == last ? std::to_string(first->number)
                                  : std::format("{}-{}", first->number, last->number);
        }
        first = nullptr;
    };
    for (const Line &line : file.lines) {
        if (line.count > 0) {
            flush();
        } else {
            first = first ? first : &line;
            last = &line;
        }
    }
    flush();
    return text;
}

// Each test that executed a line of file (target index of runs), with how
// many lines and, with condition coverage, condition outcomes it covered.
void write_tests(std::ostream &out, const FileCoverage &file, const std::vector<TestRun> &runs,
                 std::size_t index) {
    const Count conditions = summarize(file).conditions.total;
    std::vector<std::size_t> lines(runs.size());
    for (const Line &line : file.lines) {
        for (const unsigned test : line.tests) {
            ++lines[test];
        }
    }
    out << "  tests\n";
    std::size_t idle = 0;
    for (std::size_t r = 0; r < runs.size(); ++r) {
        if (lines[r] == 0) {
            ++idle;
            continue;
        }
        out << std::format("    {:<32} {:>5}/{} lines", runs[r].name, lines[r], file.lines.size());
        if (conditions > 0 && index < runs[r].targets.size()) {
            const Count covered = summarize(runs[r].targets[index].file).conditions.covered;
            out << std::format("  {}/{} conditions", covered, conditions);
        }
        out << (runs[r].status == 0 ? std::string() : std::format("  exit {}", runs[r].status))
            << '\n';
    }
    if (idle > 0) {
        out << "    (" << idle << " other test" << (idle == 1 ? "" : "s")
            << " executed none of it)\n";
    }
}

// Every line with its count and the tests that executed it.
void write_lines(std::ostream &out, const FileCoverage &file, const std::vector<TestRun> &runs) {
    out << "  line     count  tests\n";
    for (const Line &line : file.lines) {
        std::string names;
        for (const unsigned test : line.tests) {
            names += (names.empty() ? "" : ", ") + runs[test].name;
        }
        out << std::format("  {:>4} {:>9}  {}\n", line.number, line.count, names);
    }
}

} // namespace

void write_terminal(std::ostream &out, const std::vector<TargetCoverage> &targets,
                    const std::vector<TestRun> &runs, bool show_lines) {
    std::vector<FileCoverage> selected;
    for (std::size_t t = 0; t < targets.size(); ++t) {
        const TargetCoverage &target = targets[t];
        out << target.label << '\n';
        if (!target.has_data) {
            out << "  no coverage data: no instrumented object compiled " << target.file.path
                << "\n\n";
            continue;
        }
        write_summary(out, summarize(target.file));
        if (const std::string lines = uncovered(target.file); !lines.empty()) {
            out << "  uncovered  " << lines << '\n';
        }
        write_conditions(out, target.file);
        if (!runs.empty()) {
            write_tests(out, target.file, runs, t);
        }
        if (show_lines) {
            write_lines(out, target.file, runs);
        }
        out << '\n';
        selected.push_back(target.file);
    }
    if (targets.size() > 1) {
        // Over the union of the targets: a line two targets share counts once.
        Summary total;
        for (const FileCoverage &file : merge(selected)) {
            total += summarize(file);
        }
        out << "total\n";
        write_summary(out, total);
    }
}

} // namespace scopecov
