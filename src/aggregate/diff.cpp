#include "aggregate/diff.hpp"

#include <algorithm>
#include <map>

namespace scopecov {

namespace {

const TargetCoverage *find_target(const std::vector<TargetCoverage> &targets,
                                  const std::string &label) {
    const auto it = std::ranges::find(targets, label, &TargetCoverage::label);
    return it == targets.end() ? nullptr : &*it;
}

std::map<unsigned, Count> counts(const TargetCoverage *target) {
    std::map<unsigned, Count> result;
    if (target) {
        for (const Line &line : target->file.lines) {
            result[line.number] = line.count;
        }
    }
    return result;
}

TargetDiff diff_target(const std::string &label, const TargetCoverage *before,
                       const TargetCoverage *after) {
    TargetDiff diff;
    diff.label = label;
    diff.in_before = before != nullptr;
    diff.in_after = after != nullptr;
    diff.data_before = before && before->has_data;
    diff.data_after = after && after->has_data;
    if (before) {
        diff.before = summarize(before->file);
    }
    if (after) {
        diff.after = summarize(after->file);
    }
    const std::map<unsigned, Count> old_counts = counts(before);
    const std::map<unsigned, Count> new_counts = counts(after);
    const auto executed = [](const std::map<unsigned, Count> &lines, unsigned number) {
        const auto it = lines.find(number);
        return it != lines.end() && it->second > 0;
    };
    for (const auto &[number, count] : new_counts) {
        if (count > 0 && !executed(old_counts, number)) {
            diff.covered.push_back(number);
        }
    }
    for (const auto &[number, count] : old_counts) {
        if (count > 0 && !executed(new_counts, number)) {
            diff.uncovered.push_back(number);
        }
    }
    if (diff.data_before && diff.data_after) {
        diff.lines_differ = !std::ranges::equal(
            old_counts, new_counts, {}, [](const auto &entry) { return entry.first; },
            [](const auto &entry) { return entry.first; });
    }
    return diff;
}

bool less(const Ratio &after, const Ratio &before) { return after.covered < before.covered; }

} // namespace

bool RunDiff::lost() const {
    return std::ranges::any_of(targets, [](const TargetDiff &t) {
        return t.in_before && t.in_after &&
               (!t.uncovered.empty() || less(t.after.lines, t.before.lines) ||
                less(t.after.branches, t.before.branches) ||
                less(t.after.functions, t.before.functions) ||
                less(t.after.conditions, t.before.conditions));
    });
}

RunDiff diff_runs(const std::vector<TestRun> &before_runs,
                  const std::vector<TargetCoverage> &before, const std::vector<TestRun> &after_runs,
                  const std::vector<TargetCoverage> &after) {
    RunDiff diff;
    for (const TestRun &run : after_runs) {
        const auto old = std::ranges::find(before_runs, run.name, &TestRun::name);
        if (old == before_runs.end()) {
            diff.tests_added.push_back(run.name);
        } else if (old->status != run.status) {
            diff.statuses.push_back({run.name, old->status, run.status});
        }
    }
    for (const TestRun &run : before_runs) {
        if (std::ranges::find(after_runs, run.name, &TestRun::name) == after_runs.end()) {
            diff.tests_removed.push_back(run.name);
        }
    }
    for (const TargetCoverage &target : after) {
        diff.targets.push_back(
            diff_target(target.label, find_target(before, target.label), &target));
    }
    for (const TargetCoverage &target : before) {
        if (!find_target(after, target.label)) {
            diff.targets.push_back(diff_target(target.label, &target, nullptr));
        }
    }
    return diff;
}

} // namespace scopecov
