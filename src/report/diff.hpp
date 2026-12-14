#pragma once

#include "aggregate/diff.hpp"

#include <ostream>

namespace scopecov {

// The difference of two runs as text: tests added, removed or with another
// exit status, then per target its counts before and after, the lines
// newly covered and those no longer covered.
void write_diff(std::ostream &out, const RunDiff &diff);

} // namespace scopecov
