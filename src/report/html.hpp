#pragma once

#include "core/model.hpp"

#include <functional>
#include <optional>
#include <ostream>
#include <string>
#include <vector>

namespace scopecov {

// The text of a source file, or nullopt when it cannot be read.
using SourceReader = std::function<std::optional<std::string>(const std::string &path)>;

// A self-contained HTML page (no scripts, no external files): per target its
// summary, the tests that executed it, and its source with each line marked
// covered, partly covered (a branch or condition outcome missing) or not
// covered; hovering a line shows its count, tests and missing outcomes.
void write_html(std::ostream &out, const std::vector<TargetCoverage> &targets,
                const std::vector<TestRun> &runs, const SourceReader &read_source);

} // namespace scopecov
