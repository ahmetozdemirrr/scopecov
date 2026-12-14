#pragma once

#include "core/model.hpp"

#include <vector>

namespace scopecov {

// One FileCoverage per source file: the entries of a file compiled into
// several objects (a header, a source built twice) are summed. Lines come out
// in ascending order.
std::vector<FileCoverage> merge(const std::vector<FileCoverage> &files);

} // namespace scopecov
