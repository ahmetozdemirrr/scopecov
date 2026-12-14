#include "aggregate/runs.hpp"

#include <algorithm>

namespace scopecov {

namespace {

void add(FileCoverage &into, const FileCoverage &run, unsigned index) {
    for (const Line &line : run.lines) {
        const auto it = std::ranges::lower_bound(into.lines, line.number, {}, &Line::number);
        if (it == into.lines.end() || it->number != line.number) {
            continue; // not in the baseline: outside the target
        }
        it->count += line.count;
        it->branches.resize(std::max(it->branches.size(), line.branches.size()));
        for (std::size_t i = 0; i < line.branches.size(); ++i) {
            it->branches[i] += line.branches[i];
        }
        if (line.count > 0) {
            it->tests.push_back(index);
        }
    }
    for (const Function &function : run.functions) {
        for (Function &f : into.functions) {
            if (f.name == function.name && f.first_line == function.first_line) {
                f.count += function.count;
            }
        }
    }
}

} // namespace

std::vector<TargetCoverage> combine(std::vector<TargetCoverage> baseline,
                                    const std::vector<TestRun> &runs) {
    for (std::size_t r = 0; r < runs.size(); ++r) {
        for (std::size_t t = 0; t < baseline.size(); ++t) {
            if (baseline[t].has_data && runs[r].targets[t].has_data) {
                add(baseline[t].file, runs[r].targets[t].file, static_cast<unsigned>(r));
            }
        }
    }
    return baseline;
}

} // namespace scopecov
