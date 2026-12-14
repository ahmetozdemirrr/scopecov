#pragma once

#include "core/model.hpp"

#include <vector>

namespace scopecov {

// One FileCoverage per source file: the entries of a file compiled into
// several objects (a header, a source built twice) are summed. Lines come out
// in ascending order.
std::vector<FileCoverage> merge(const std::vector<FileCoverage> &files);

// Adds the counts of from (a line of the same number) to into: execution and
// branch counts are summed, condition outcomes covered by either are covered.
void add_counts(Line &into, const Line &from);

} // namespace scopecov
