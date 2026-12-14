#pragma once

#include "aggregate/summary.hpp"
#include "core/model.hpp"

#include <string>
#include <vector>

namespace scopecov {

// One target in two runs, matched by label; lines are matched by number.
struct TargetDiff {
    std::string label;
    bool in_before = false;
    bool in_after = false;
    bool data_before = false; // has_data
    bool data_after = false;
    Summary before;
    Summary after;
    std::vector<unsigned> covered;   // executed now, not before (or not there before)
    std::vector<unsigned> uncovered; // executed before, not now (or not there now)
    bool lines_differ = false;       // the executable lines differ: the source changed
};

struct StatusChange {
    std::string name;
    int before = 0;
    int after = 0;
};

struct RunDiff {
    std::vector<std::string> tests_added;
    std::vector<std::string> tests_removed;
    std::vector<StatusChange> statuses; // tests in both whose exit status changed
    std::vector<TargetDiff> targets;    // in the order of after, then those only before

    // Whether a target in both runs lost coverage: a line no longer executed,
    // or fewer covered lines, branches, functions or condition outcomes.
    bool lost() const;
};

RunDiff diff_runs(const std::vector<TestRun> &before_runs,
                  const std::vector<TargetCoverage> &before, const std::vector<TestRun> &after_runs,
                  const std::vector<TargetCoverage> &after);

} // namespace scopecov
