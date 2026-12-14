#pragma once

#include "core/model.hpp"

#include <ostream>
#include <vector>

namespace scopecov {

// A plain-text report: per target its line, branch and function coverage, its
// uncovered lines and, given runs, the tests that executed it; show_lines adds
// every line with its count and tests. With several targets, a total over
// their union.
void write_terminal(std::ostream &out, const std::vector<TargetCoverage> &targets,
                    const std::vector<TestRun> &runs = {}, bool show_lines = false);

} // namespace scopecov
