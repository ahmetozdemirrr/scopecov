#pragma once

#include "core/model.hpp"

#include <string_view>
#include <vector>

namespace scopecov {

// A JSON report of scopecov (docs/json-report.md, format 1) read back: the
// tests run (name and status only) and the coverage of each target.
struct SavedReport {
    std::vector<TestRun> runs;
    std::vector<TargetCoverage> targets;
};

// Throws json::Error on malformed JSON and std::runtime_error on another
// format.
SavedReport parse_report_json(std::string_view text);

} // namespace scopecov
