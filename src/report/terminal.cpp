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

} // namespace

void write_terminal(std::ostream &out, const std::vector<TargetCoverage> &targets) {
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
