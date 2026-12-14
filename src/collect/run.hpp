#pragma once

#include "support/process.hpp"

#include <filesystem>
#include <vector>

namespace scopecov {

// Runs a test with its coverage data written under prefix (GCOV_PREFIX):
// an object's .gcda goes to prefix/<the object's absolute path without its
// root>, so that the build tree stays untouched and runs do not mix.
Output run_with_prefix(Command command, const std::filesystem::path &prefix);

// A copy of each .gcno in notes under dir, at the place run_with_prefix puts
// its .gcda; gcov reads the two side by side. With data_only, only the notes
// whose .gcda is there. Returns the copies.
std::vector<std::filesystem::path> mirror_notes(const std::vector<std::filesystem::path> &notes,
                                                const std::filesystem::path &dir, bool data_only);

} // namespace scopecov
