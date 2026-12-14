#include "aggregate/merge.hpp"

#include "core/path.hpp"

#include <algorithm>
#include <iterator>
#include <map>

namespace scopecov {

namespace {

// The outcomes neither side left uncovered.
std::vector<unsigned> both(const std::vector<unsigned> &a, const std::vector<unsigned> &b) {
    std::vector<unsigned> result;
    std::ranges::set_intersection(a, b, std::back_inserter(result));
    return result;
}

void add_line(std::map<unsigned, Line> &lines, const Line &line) {
    auto [it, inserted] = lines.try_emplace(line.number, line);
    if (!inserted) {
        add_counts(it->second, line);
    }
}

void add_function(std::vector<Function> &functions, const Function &function) {
    const auto same = [&function](const Function &f) {
        return f.name == function.name && f.first_line == function.first_line;
    };
    if (const auto it = std::ranges::find_if(functions, same); it != functions.end()) {
        it->count += function.count;
    } else {
        functions.push_back(function);
    }
}

} // namespace

void add_counts(Line &into, const Line &from) {
    into.count += from.count;
    if (into.branches.size() < from.branches.size()) {
        into.branches.resize(from.branches.size());
    }
    for (std::size_t i = 0; i < from.branches.size(); ++i) {
        into.branches[i] += from.branches[i];
    }
    // An outcome covered by either side is covered, as when gcc merges .gcda
    // files (it ORs the condition bitmaps).
    for (std::size_t i = 0; i < from.conditions.size(); ++i) {
        if (i == into.conditions.size()) {
            into.conditions.push_back(from.conditions[i]);
            continue;
        }
        Condition &decision = into.conditions[i];
        if (decision.outcomes == from.conditions[i].outcomes) {
            decision.not_true = both(decision.not_true, from.conditions[i].not_true);
            decision.not_false = both(decision.not_false, from.conditions[i].not_false);
        }
    }
}

std::vector<FileCoverage> merge(const std::vector<FileCoverage> &files) {
    std::vector<FileCoverage> merged;
    std::vector<std::map<unsigned, Line>> lines;
    for (const FileCoverage &file : files) {
        const auto same = [&file](const FileCoverage &f) { return same_path(f.path, file.path); };
        auto it = std::ranges::find_if(merged, same);
        if (it == merged.end()) {
            merged.push_back({file.path, {}, {}});
            lines.emplace_back();
            it = std::prev(merged.end());
        }
        const auto index = static_cast<std::size_t>(it - merged.begin());
        for (const Line &line : file.lines) {
            add_line(lines[index], line);
        }
        for (const Function &function : file.functions) {
            add_function(it->functions, function);
        }
    }
    for (std::size_t i = 0; i < merged.size(); ++i) {
        for (auto &[number, line] : lines[i]) {
            merged[i].lines.push_back(std::move(line));
        }
    }
    return merged;
}

} // namespace scopecov
