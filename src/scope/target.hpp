#pragma once

#include "core/model.hpp"

#include <string>
#include <string_view>
#include <vector>

namespace scopecov {

// A part of a source file to report on: line ranges, functions, or (both
// empty) the whole file.
struct Target {
    std::string label; // as the user wrote it
    std::string file;
    std::vector<LineRange> ranges;
    std::vector<std::string> functions;
};

// FILE[:RANGES][@FUNCTIONS], e.g. src/a.c:10-20,42@parse,emit. RANGES is a
// comma-separated list of N or N-M; FUNCTIONS a comma-separated list of names.
// std::invalid_argument for a malformed spec.
Target parse_target(std::string_view spec);

// The coverage of each target, taken from merged files. Relative target paths
// are resolved against root. std::runtime_error for a function that the file
// does not define.
std::vector<TargetCoverage> select(const std::vector<FileCoverage> &files,
                                   const std::vector<Target> &targets, std::string_view root);

// Marks stale the targets whose file is one of sources (as gcov names them:
// absolute, or relative to an unknown compile directory, so matched as a
// trailing part of the path).
void mark_stale(std::vector<TargetCoverage> &targets, const std::vector<std::string> &sources);

} // namespace scopecov
