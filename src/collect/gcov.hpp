#pragma once

#include <filesystem>
#include <string>
#include <string_view>
#include <vector>

namespace scopecov {

struct GcovOutput {
    std::string json;                  // one JSON document per line
    std::vector<std::string> messages; // what gcov printed besides
    // Sources changed since they were compiled, as gcov names them (relative
    // to the compile directory, or absolute): their lines no longer match.
    std::vector<std::string> stale_sources;
};

// Runs gcov (with branch counts, JSON to stdout) on the given .gcno files; an
// object without a .gcda counts as never executed. With conditions, gcov also
// reports condition coverage (-g, gcov >= 14). std::runtime_error when gcov
// cannot run or fails.
GcovOutput run_gcov(const std::string &gcov, const std::vector<std::filesystem::path> &notes,
                    bool conditions = false);

// The major version of gcov, from `gcov --version`; 0 when it cannot be told.
unsigned gcov_major_version(const std::string &gcov);
// The major version in what `gcov --version` printed; 0 if there is none.
unsigned parse_gcov_version(std::string_view text);

} // namespace scopecov
