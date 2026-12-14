#pragma once

#include "core/model.hpp"

#include <ostream>
#include <vector>

namespace scopecov {

// The machine-readable report (format 1), e.g. for the editor extension:
// {"format": 1, "tests": [{"name", "status"}],
//  "targets": [{"label", "path", "has_data",
//               "summary": {"lines"|"branches"|"functions"|"conditions": {"covered", "total"}},
//               "lines": [{"line", "count", "branches": [..], "conditions": [{"outcomes",
//                          "covered", "not_true", "not_false"}], "tests": [index..]}],
//               "functions": [{"name", "first_line", "last_line", "count"}]}]}
void write_json(std::ostream &out, const std::vector<TargetCoverage> &targets,
                const std::vector<TestRun> &runs);

} // namespace scopecov
