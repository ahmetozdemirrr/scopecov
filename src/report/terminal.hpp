#pragma once

#include "core/model.hpp"

#include <ostream>
#include <vector>

namespace scopecov {

// A plain-text report: per target its line, branch and function coverage and
// its uncovered lines; with several targets, a total over their union.
void write_terminal(std::ostream &out, const std::vector<TargetCoverage> &targets);

} // namespace scopecov
