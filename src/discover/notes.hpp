#pragma once

#include <filesystem>
#include <vector>

namespace scopecov {

// Every .gcno file under build_dir, absolute and sorted.
// std::runtime_error when build_dir is not a directory.
std::vector<std::filesystem::path> find_notes(const std::filesystem::path &build_dir);

} // namespace scopecov
