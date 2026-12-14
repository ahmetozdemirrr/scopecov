#include "report/diff.hpp"

#include <format>
#include <string>
#include <vector>

namespace scopecov {

namespace {

void write_ratio(std::ostream &out, std::string_view name, const Ratio &before,
                 const Ratio &after) {
    const auto delta =
        static_cast<long long>(after.covered) - static_cast<long long>(before.covered);
    std::string line = std::format("  {:<10}{:>12} -> {:<10}", name,
                                   std::format("{}/{}", before.covered, before.total),
                                   std::format("{}/{}", after.covered, after.total));
    if (delta != 0) {
        line += std::format("{:>6}", std::format("{:+}", delta));
    }
    out << line.substr(0, line.find_last_not_of(' ') + 1) << '\n';
}

// "4, 7-9": runs of consecutive numbers.
std::string numbers(const std::vector<unsigned> &lines) {
    std::string text;
    for (std::size_t i = 0; i < lines.size();) {
        std::size_t j = i;
        while (j + 1 < lines.size() && lines[j + 1] == lines[j] + 1) {
            ++j;
        }
        text += text.empty() ? "" : ", ";
        text += i == j ? std::to_string(lines[i]) : std::format("{}-{}", lines[i], lines[j]);
        i = j + 1;
    }
    return text;
}

void write_target(std::ostream &out, const TargetDiff &t) {
    out << t.label << '\n';
    if (!t.in_before || !t.in_after) {
        out << (t.in_before ? "  only in the old report\n" : "  only in the new report\n");
        return;
    }
    if (!t.data_before || !t.data_after) {
        out << "  no coverage data in the "
            << (!t.data_before && !t.data_after ? "two reports"
                : t.data_before                 ? "new report"
                                                : "old report")
            << '\n';
        if (!t.data_before && !t.data_after) {
            return;
        }
    }
    write_ratio(out, "lines", t.before.lines, t.after.lines);
    write_ratio(out, "branches", t.before.branches, t.after.branches);
    write_ratio(out, "functions", t.before.functions, t.after.functions);
    if (t.before.conditions.total > 0 || t.after.conditions.total > 0) {
        write_ratio(out, "conditions", t.before.conditions, t.after.conditions);
    }
    if (!t.covered.empty()) {
        out << "  newly covered      " << numbers(t.covered) << '\n';
    }
    if (!t.uncovered.empty()) {
        out << "  no longer covered  " << numbers(t.uncovered) << '\n';
    }
    if (t.lines_differ) {
        out << "  NOTE: the executable lines differ, the source changed between the runs; "
               "lines are matched by number\n";
    }
}

} // namespace

void write_diff(std::ostream &out, const RunDiff &diff) {
    if (!diff.tests_added.empty() || !diff.tests_removed.empty() || !diff.statuses.empty()) {
        out << "tests\n";
        for (const std::string &name : diff.tests_added) {
            out << "  added    " << name << '\n';
        }
        for (const std::string &name : diff.tests_removed) {
            out << "  removed  " << name << '\n';
        }
        for (const StatusChange &change : diff.statuses) {
            out << "  status   " << change.name << ": exit " << change.before << " -> "
                << change.after << '\n';
        }
    }
    for (const TargetDiff &target : diff.targets) {
        write_target(out, target);
    }
}

} // namespace scopecov
