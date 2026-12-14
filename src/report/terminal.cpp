#include "report/terminal.hpp"

#include "aggregate/merge.hpp"
#include "aggregate/summary.hpp"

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

// Each test that executed a line of file, with how many lines it executed.
void write_tests(std::ostream &out, const FileCoverage &file, const std::vector<TestRun> &runs) {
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
        out << std::format("    {:<32} {:>5}/{} lines", runs[r].name, lines[r], file.lines.size())
            << (runs[r].status == 0 ? std::string() : std::format("  exit {}", runs[r].status))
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
    for (const TargetCoverage &target : targets) {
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
        if (!runs.empty()) {
            write_tests(out, target.file, runs);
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
