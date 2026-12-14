#include "aggregate/merge.hpp"

#include "core/path.hpp"

#include <algorithm>
#include <map>

namespace scopecov {

namespace {

void add_line(std::map<unsigned, Line> &lines, const Line &line) {
    auto [it, inserted] = lines.try_emplace(line.number, line);
    if (inserted) {
        return;
    }
    Line &into = it->second;
    into.count += line.count;
    if (into.branches.size() < line.branches.size()) {
        into.branches.resize(line.branches.size());
    }
    for (std::size_t i = 0; i < line.branches.size(); ++i) {
        into.branches[i] += line.branches[i];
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
