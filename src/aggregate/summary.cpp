#include "aggregate/summary.hpp"

namespace scopecov {

namespace {

void count(Ratio &ratio, Count executions) {
    ++ratio.total;
    if (executions > 0) {
        ++ratio.covered;
    }
}

Ratio &operator+=(Ratio &into, const Ratio &other) {
    into.covered += other.covered;
    into.total += other.total;
    return into;
}

} // namespace

Summary summarize(const FileCoverage &file) {
    Summary summary;
    for (const Line &line : file.lines) {
        count(summary.lines, line.count);
        for (const Count branch : line.branches) {
            count(summary.branches, branch);
        }
        for (const Condition &decision : line.conditions) {
            summary.conditions.covered += decision.covered();
            summary.conditions.total += decision.outcomes;
        }
    }
    for (const Function &function : file.functions) {
        count(summary.functions, function.count);
    }
    return summary;
}

Summary &operator+=(Summary &into, const Summary &other) {
    into.lines += other.lines;
    into.branches += other.branches;
    into.functions += other.functions;
    into.conditions += other.conditions;
    return into;
}

} // namespace scopecov
