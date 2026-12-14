#pragma once

#include <filesystem>
#include <string>
#include <vector>

namespace scopecov {

struct GcovOutput {
    std::string json;                  // one JSON document per line
    std::vector<std::string> messages; // what gcov printed besides
};

// Runs gcov (with branch counts, JSON to stdout) on the given .gcno files; an
// object without a .gcda counts as never executed. std::runtime_error when
// gcov cannot run or fails.
GcovOutput run_gcov(const std::string &gcov, const std::vector<std::filesystem::path> &notes);

} // namespace scopecov
