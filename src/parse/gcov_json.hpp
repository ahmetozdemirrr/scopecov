#pragma once

#include "core/model.hpp"

#include <string_view>
#include <vector>

namespace scopecov {

// The files of gcov's JSON output (`gcov --json-format --stdout`): one
// document per line, blank lines ignored. A source path is made absolute
// against the document's current_working_directory. A file compiled into
// several objects appears once per object; aggregate merges them.
std::vector<FileCoverage> parse_gcov_json(std::string_view text);

} // namespace scopecov
