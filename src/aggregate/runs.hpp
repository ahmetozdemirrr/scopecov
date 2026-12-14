#pragma once

#include "core/model.hpp"

#include <vector>

namespace scopecov {

// The targets of baseline (a run that executed nothing, so that every line
// is there) with the counts of every run added. Line::tests lists the runs
// that executed each line, as indices into runs; each run has the targets of
// baseline, in the same order.
std::vector<TargetCoverage> combine(std::vector<TargetCoverage> baseline,
                                    const std::vector<TestRun> &runs);

} // namespace scopecov
